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
    if(getenv("INJECT_TIMEOUT") && !strcmp(phase,"sample"))result=GL_TIMEOUT_EXPIRED;
#endif
    printf("FENCE %s result=%#x\n",phase,result);
    REQUIRE(result==GL_ALREADY_SIGNALED || result==GL_CONDITION_SATISFIED);
    glDeleteSync(fence);
    gl_ok("fence");
}

enum { SIZE=256, TILE=64, COUNT=TILE*TILE, ACROSS=SIZE/TILE, TILES=ACROSS*ACROSS };
typedef unsigned char rgba[4];

static void compare(rgba *pixels,int tile,int u,int v)
{
    int first=-1, wrong=0, zero=0, sentinel=0, opaque=0, alpha_only=0;
    for(int i=0;i<COUNT;i++){
        int x=u+i%TILE, y=v+i/TILE;
        const unsigned char *p=pixels[i];
        const rgba want={x,y,x^y,255};
        if(!memcmp(p,(rgba){0,0,0,0},4))zero++;
        if(!memcmp(p,(rgba){165,165,165,165},4))sentinel++;
        if(p[3]==255)opaque++;
        if(memcmp(p,want,4)){
            if(first<0)first=i;
            wrong++;
            if(!memcmp(p,want,3))alpha_only++;
        }
    }
    printf("STATS pixels=4096 mismatch=%d zero=%d sentinel=%d opaque=%d alpha_only=%d\n",
           wrong,zero,sentinel,opaque,alpha_only);
    if(first>=0){
        int x=u+first%TILE, y=v+first/TILE;
        const unsigned char *p=pixels[first];
        fprintf(stderr,"FAIL texture size=256 tile=%d xy=%d,%d got=%u,%u,%u,%u expected=%d,%d,%d,255\n",
                tile,x,y,p[0],p[1],p[2],p[3],x,y,x^y);
        exit(1);
    }
}

static void test_image(GLuint sampler)
{
    static rgba input[SIZE*SIZE];
    puts("BEGIN image texture size=256");
    GLuint tex;
    glGenTextures(1,&tex);
    glBindTexture(GL_TEXTURE_2D,tex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    for(int i=0;i<SIZE*SIZE;i++){
        int x=i%SIZE, y=i/SIZE;
        input[i][0]=x;
        input[i][1]=y;
        input[i][2]=x^y;
        input[i][3]=255;
    }
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,SIZE,SIZE,0,GL_RGBA,GL_UNSIGNED_BYTE,input);
    gl_ok("glTexImage2D");
    wait_once("upload");
    glUseProgram(sampler);
    glViewport(0,0,TILE,TILE);
    GLint origin=glGetUniformLocation(sampler,"origin");
    REQUIRE(origin>=0);
    for(int tile=0;tile<TILES;tile++){
        int u=(tile%ACROSS)*TILE, v=(tile/ACROSS)*TILE;
        printf("BEGIN tile=%d x=%d y=%d\n",tile,u,v);
        glUniform2i(origin,u,v);
        gl_ok("sampler state");
        glDrawArrays(GL_TRIANGLES,0,3);
        wait_once("sample");
        rgba pixels[COUNT];
        memset(pixels,0xa5,sizeof pixels);
        puts("BEGIN glReadPixels");
        glReadPixels(0,0,TILE,TILE,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
        gl_ok("glReadPixels");
#ifdef HOST_CONTROL
        if(getenv("INJECT_LAST") && tile==TILES-1)pixels[COUNT-1][3]=0;
        if(getenv("INJECT_FIRST"))pixels[0][3]=0;
        if(getenv("INJECT_ZERO"))memset(pixels,0,sizeof pixels);
        if(getenv("INJECT_STALE") && tile==4){
            pixels[0][1]=0;
            pixels[0][2]=0;
        }
#endif
        compare(pixels,tile,u,v);
        printf("PASS tile=%d pixels=%d\n",tile,COUNT);
    }
    glDeleteTextures(1,&tex);
    gl_ok("texture cleanup");
    puts("PASS image texture size=256 pixels=65536");
}
int main(int argc,char **argv)
{
    setbuf(stdout,NULL);
    if(argc!=3 || strcmp(argv[2],"texture"))return 2;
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
    test_image(sampler);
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
