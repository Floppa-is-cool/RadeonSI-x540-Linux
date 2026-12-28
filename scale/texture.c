// SPDX-License-Identifier: MIT
// EGL setup and renderer predicate adapted from exp1.3/render.c.
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <gbm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

#define REQUIRE(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d %s EGL=%#x errno=%d\n",__LINE__,#x,eglGetError(),errno); exit(1); } } while (0)
static void gl_ok(const char *op)
{
    GLenum err=glGetError();
    if(err!=GL_NO_ERROR){fprintf(stderr,"FAIL %s GL=%#x\n",op,err);exit(1);}
}
static GLuint compile(GLenum type,const char *src)
{
    GLuint id=glCreateShader(type);
    glShaderSource(id,1,&src,NULL);
    glCompileShader(id);
    GLint ok=0;
    glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if(!ok){
        char msg[2048]={0};
        glGetShaderInfoLog(id,sizeof msg,NULL,msg);
        fprintf(stderr,"FAIL shader %x %s\n",type,msg);
        exit(1);
    }
    return id;
}
static GLuint program(const char *label,const char *frag)
{
    printf("BEGIN compile %s\n",label);
    GLuint id=glCreateProgram();
    glAttachShader(id,compile(GL_VERTEX_SHADER,"#version 330 core\n"
        "void main(){ vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(2*p-1,0,1); }"));
    glAttachShader(id,compile(GL_FRAGMENT_SHADER,frag));
    glLinkProgram(id);
    GLint ok=0;
    glGetProgramiv(id,GL_LINK_STATUS,&ok);
    if(!ok){
        char msg[2048]={0};
        glGetProgramInfoLog(id,sizeof msg,NULL,msg);
        fprintf(stderr,"FAIL link %s %s\n",label,msg);
        exit(1);
    }
    gl_ok("compile and link");
    printf("PASS GLSL 330 %s\n",label);
    return id;
}
static void wait_once(const char *phase)
{
    gl_ok(phase);
    GLsync fence=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
    REQUIRE(fence);
    GLenum result=glClientWaitSync(fence,GL_SYNC_FLUSH_COMMANDS_BIT,5000000000ULL);
#ifdef HOST_CONTROL
    if(getenv("INJECT_TIMEOUT") && !strcmp(phase,"producer"))result=GL_TIMEOUT_EXPIRED;
#endif
    printf("FENCE %s result=%#x\n",phase,result);
    REQUIRE(result==GL_ALREADY_SIGNALED || result==GL_CONDITION_SATISFIED);
    glDeleteSync(fence);
    gl_ok("fence");
}

enum { TILE=64, LARGE=256 };
typedef unsigned char rgba[4];
static void expected(rgba c,int x,int y,int generated)
{
    c[0]=generated ? 255-x : x;
    c[1]=y;
    c[2]=x^y;
    c[3]=255;
}
static void test_image(int n,int generated,GLuint sampler,GLuint read_fb)
{
    static rgba input[LARGE*LARGE];
    const char *kind=generated?"target":"texture";
    printf("BEGIN image %s size=%d\n",kind,n);
    GLuint tex;
    glGenTextures(1,&tex);
    glBindTexture(GL_TEXTURE_2D,tex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    if(!generated)
        for(int i=0;i<n*n;i++)expected(input[i],i%n,i/n,0);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,n,n,0,GL_RGBA,GL_UNSIGNED_BYTE,generated?NULL:input);
    gl_ok("glTexImage2D");
    if(generated){
        GLuint fb;
        glGenFramebuffers(1,&fb);
        glBindFramebuffer(GL_FRAMEBUFFER,fb);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
        glBindTexture(GL_TEXTURE_2D,0);
        REQUIRE(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
        GLuint producer=program("producer","#version 330 core\nout vec4 color;"
            "void main(){ivec2 p=ivec2(gl_FragCoord.xy);"
            "color=vec4(255-p.x,p.y,p.x^p.y,255)/255.0;}");
        glUseProgram(producer);
        glViewport(0,0,n,n);
        gl_ok("producer state");
        puts("BEGIN producer draw");
        glDrawArrays(GL_TRIANGLES,0,3);
        wait_once("producer");
        glBindFramebuffer(GL_FRAMEBUFFER,read_fb);
        glDeleteFramebuffers(1,&fb);
        glBindTexture(GL_TEXTURE_2D,tex);
        glDeleteProgram(producer);
    }else{
        wait_once("upload");
    }
    glUseProgram(sampler);
    glViewport(0,0,TILE,TILE);
    GLint origin=glGetUniformLocation(sampler,"origin");
    REQUIRE(origin>=0);
    int tile=0;
    for(int y=0;y<n;y+=TILE)for(int x=0;x<n;x+=TILE){
        printf("BEGIN tile=%d x=%d y=%d\n",tile,x,y);
        glUniform2i(origin,x,y);
        gl_ok("sampler state");
        glDrawArrays(GL_TRIANGLES,0,3);
        wait_once("sample");
        rgba pixels[TILE*TILE];
        memset(pixels,0xa5,sizeof pixels);
        puts("BEGIN glReadPixels");
        glReadPixels(0,0,TILE,TILE,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
        gl_ok("glReadPixels");
#ifdef HOST_CONTROL
        if(getenv("INJECT_LAST") && tile==15)pixels[TILE*TILE-1][3]=0;
        if(getenv("INJECT_TILE") && tile==1)pixels[0][0]^=64;
#endif
        for(int i=0;i<TILE*TILE;i++){
            int u=x+i%TILE,v=y+i/TILE;
            rgba want;
            expected(want,u,v,generated);
            unsigned char *got=pixels[i];
            if(memcmp(want,got,4)){
                fprintf(stderr,"FAIL %s size=%d tile=%d xy=%d,%d got=%u,%u,%u,%u expected=%u,%u,%u,%u\n",
                    kind,n,tile,u,v,got[0],got[1],got[2],got[3],want[0],want[1],want[2],want[3]);
                exit(1);
            }
        }
        printf("PASS tile=%d pixels=4096\n",tile++);
    }
    glDeleteTextures(1,&tex);
    gl_ok("texture cleanup");
    printf("PASS image %s size=%d pixels=%d\n",kind,n,n*n);
}
int main(int argc,char **argv)
{
    setbuf(stdout,NULL);
    if(argc!=3 || (strcmp(argv[2],"texture") && strcmp(argv[2],"target")))return 2;
#ifdef HOST_CONTROL
    EGLDisplay d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,NULL,NULL);
#else
    int fd=open(argv[1],O_RDWR|O_CLOEXEC);
    REQUIRE(fd>=0);
    puts("BEGIN gbm_create_device");
    struct gbm_device *g=gbm_create_device(fd);
    REQUIRE(g);
    EGLDisplay d=eglGetPlatformDisplay(EGL_PLATFORM_GBM_KHR,g,NULL);
#endif
    REQUIRE(d!=EGL_NO_DISPLAY && eglInitialize(d,NULL,NULL));
    REQUIRE(eglBindAPI(EGL_OPENGL_API));
    EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
    puts("BEGIN eglCreateContext");
    EGLContext c=eglCreateContext(d,EGL_NO_CONFIG_KHR,EGL_NO_CONTEXT,attr);
    REQUIRE(c!=EGL_NO_CONTEXT);
    REQUIRE(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,c));
    const char *r=(const char*)glGetString(GL_RENDERER);
    REQUIRE(r);
    printf("GL_RENDERER=%s\nGL_VERSION=%s\n",r,glGetString(GL_VERSION));
    const char prefix[]="Samsung Xclipse 540 (experimental) (radeonsi, rembrandt, ACO, DRM 3.49";
#ifdef HOST_CONTROL
    REQUIRE(strncmp(r,prefix,sizeof prefix-1) && strstr(r,"llvmpipe"));
    puts("HOST CONTROL ONLY: software correctly rejected by native predicate");
#else
    REQUIRE(!strncmp(r,prefix,sizeof prefix-1));
#endif
    glDisable(GL_DITHER);
    GLuint vao,fb,rb;
    glGenVertexArrays(1,&vao);
    glBindVertexArray(vao);
    glGenFramebuffers(1,&fb);
    glBindFramebuffer(GL_FRAMEBUFFER,fb);
    glGenRenderbuffers(1,&rb);
    glBindRenderbuffer(GL_RENDERBUFFER,rb);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,TILE,TILE);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb);
    REQUIRE(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    GLuint sampler=program("sampler","#version 330 core\nuniform sampler2D image0;"
        "uniform ivec2 origin; out vec4 color;"
        "void main(){color=texelFetch(image0,origin+ivec2(gl_FragCoord.xy),0);}");
    glUseProgram(sampler);
    GLint image=glGetUniformLocation(sampler,"image0");
    REQUIRE(image>=0);
    glUniform1i(image,0);
    gl_ok("sampler setup");
    if(!strcmp(argv[2],"texture")){
        test_image(TILE,0,sampler,fb);
        test_image(LARGE,0,sampler,fb);
    }else test_image(LARGE,1,sampler,fb);
    REQUIRE(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));
    REQUIRE(eglDestroyContext(d,c));
    REQUIRE(eglTerminate(d));
#ifndef HOST_CONTROL
    gbm_device_destroy(g);
    close(fd);
#endif
    printf("PASS %s complete\n",argv[2]);
    return 0;
}
