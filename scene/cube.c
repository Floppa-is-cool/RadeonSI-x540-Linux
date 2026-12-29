// SPDX-License-Identifier: MIT
// Native diagnostic. HOST_CONTROL is compiled separately for offline testing.
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <gbm.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL line=%d %s\n",__LINE__,#x); exit(1);} } while(0)
#include "pattern.h"
static GLuint shader(GLenum type,const char *src)
{
    GLuint id=glCreateShader(type);
    glShaderSource(id,1,&src,NULL);
    glCompileShader(id);
    GLint ok=0;
    glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if(!ok){
        char msg[2048]={0};
        glGetShaderInfoLog(id,sizeof msg,NULL,msg);
        fprintf(stderr,"%s\n",msg);
        exit(1);
    }
    return id;
}
static void draw(GLint rot,int c,int s)
{
    // Four vertical cube faces. The horizontal faces have zero projected area.
    glUniform2f(rot,c/5.f,s/5.f);
    glDepthFunc(GL_ALWAYS);
    glDrawArrays(GL_TRIANGLES,0,6); // writes background and far depth via graphics
    glDepthFunc(GL_LESS);
#ifdef HOST_CONTROL
    if(getenv("INJECT_DEPTH"))glDepthFunc(GL_ALWAYS);
#endif
    glDrawArrays(GL_TRIANGLES,6,24); // nearer faces first, rear faces last
    CHECK(glGetError()==GL_NO_ERROR);
    puts("BEGIN depth fence");
    GLsync fence=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
    CHECK(fence);
    GLenum r=glClientWaitSync(fence,GL_SYNC_FLUSH_COMMANDS_BIT,2000000000ULL);
#ifdef HOST_CONTROL
    if(getenv("INJECT_TIMEOUT"))r=GL_TIMEOUT_EXPIRED;
#endif
    printf("FENCE depth result=%#x\n",r);
    CHECK(r==GL_ALREADY_SIGNALED || r==GL_CONDITION_SATISFIED);
    glDeleteSync(fence);
    CHECK(glGetError()==GL_NO_ERROR);
}
static uint8_t rgba[N][N][4];
static unsigned rgb(int x,int y)
{
    uint8_t *p=rgba[y][x];
    return (p[0]<<16)|(p[1]<<8)|p[2];
}
static void verify(int frame)
{
    puts("BEGIN depth read");
    glReadPixels(0,0,N,N,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    CHECK(glGetError()==GL_NO_ERROR);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        unsigned expected=reference(frame,x,y);
        if(rgb(x,y)!=expected || rgba[y][x][3]!=255){
            fprintf(stderr,"FAIL depth frame=%d xy=%d,%d got=%06x want=%06x\n",
                    frame,x,y,rgb(x,y),expected);
            exit(1);
        }
    }
    printf("PASS depth frame=%d pixels=4096\n",frame);
}
int main(int argc,char **argv)
{
    setbuf(stdout,NULL);
    if(argc!=2)return 2;
#ifdef HOST_CONTROL
    (void)argv;
    EGLDisplay e=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,NULL,NULL);
#else
    puts("BEGIN native GBM");
    int fd=open(argv[1],O_RDWR|O_CLOEXEC);
    CHECK(fd>=0);
    struct gbm_device *g=gbm_create_device(fd);
    CHECK(g);
    EGLDisplay e=eglGetPlatformDisplay(EGL_PLATFORM_GBM_KHR,g,NULL);
#endif
    CHECK(eglInitialize(e,NULL,NULL) && eglBindAPI(EGL_OPENGL_API));
    const EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
    EGLContext ctx=eglCreateContext(e,EGL_NO_CONFIG_KHR,EGL_NO_CONTEXT,attr);
    CHECK(ctx!=EGL_NO_CONTEXT && eglMakeCurrent(e,EGL_NO_SURFACE,EGL_NO_SURFACE,ctx));
    const char *renderer=(const char*)glGetString(GL_RENDERER);
    CHECK(renderer);
    printf("GL_RENDERER=%s\nGL_VERSION=%s\n",renderer,glGetString(GL_VERSION));
    const char prefix[]="Samsung Xclipse 540 (experimental) (radeonsi, rembrandt, ACO, DRM 3.49,";
#ifdef HOST_CONTROL
    CHECK(strncmp(renderer,prefix,sizeof prefix-1) && strstr(renderer,"llvmpipe"));
    puts("HOST CONTROL ONLY software rejected by native predicate");
#else
    CHECK(!strncmp(renderer,prefix,sizeof prefix-1));
#endif
    puts("BEGIN RGBA8 D24 framebuffer");
    GLuint f,color,depth,vao,p=glCreateProgram();
    glGenVertexArrays(1,&vao);
    glBindVertexArray(vao);
    glGenFramebuffers(1,&f);
    glBindFramebuffer(GL_FRAMEBUFFER,f);
    glGenRenderbuffers(1,&color);
    glBindRenderbuffer(GL_RENDERBUFFER,color);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,N,N);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,color);
    glGenRenderbuffers(1,&depth);
    glBindRenderbuffer(GL_RENDERBUFFER,depth);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,N,N);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
    CHECK(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    GLint bits=0;
    glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,
                                           GL_FRAMEBUFFER_ATTACHMENT_DEPTH_SIZE,&bits);
    printf("DEPTH bits=%d\n",bits);
    CHECK(bits==24 && glGetError()==GL_NO_ERROR);
    puts("BEGIN compile cube");
    glAttachShader(p,shader(GL_VERTEX_SHADER,"#version 330 core\n"
        "uniform vec2 rot; flat out vec3 col;"
        "void main(){int face=gl_VertexID/6; int i=int[6](0,1,2,2,1,3)[gl_VertexID%6];"
        "vec2 a=vec2(i&1,i>>1)*2.-1.;"
        "if(face==0){col=vec3(0,0,1);gl_Position=vec4(a,0.95,1);return;}"
        "vec2 q=face==1?vec2(a.x,1):face==2?vec2(-1,a.x):face==3?vec2(a.x,-1):vec2(1,a.x);"
        "col=face==1?vec3(1,0,0):face==2?vec3(0,1,1):vec3(0,1,0);"
        "gl_Position=vec4(dot(rot,q)*18.,a.y*18.+4.,dot(vec2(rot.y,-rot.x),q)*18.,32.);}"));
    glAttachShader(p,shader(GL_FRAGMENT_SHADER,"#version 330 core\n"
        "flat in vec3 col; out vec4 pixel; void main(){pixel=vec4(col,1);}"));
    glLinkProgram(p);
    GLint ok=0;
    glGetProgramiv(p,GL_LINK_STATUS,&ok);
    CHECK(ok);
    glUseProgram(p);
    GLint rot=glGetUniformLocation(p,"rot");
    CHECK(rot>=0);
    glViewport(0,0,N,N);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_DITHER);
    CHECK(glGetError()==GL_NO_ERROR);
    puts("PASS GLSL 330 cube");
    FILE *out=fopen("cube.rgba","wbx");
    CHECK(out);
    for(int i=0;i<POSES;i++){
        printf("BEGIN depth frame=%d\n",i);
        draw(rot,angles[i][0],angles[i][1]);
        verify(i);
        CHECK(fwrite(rgba,1,sizeof rgba,out)==sizeof rgba && !fflush(out));
    }
    CHECK(!fclose(out));
    CHECK(eglMakeCurrent(e,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));
    CHECK(eglDestroyContext(e,ctx) && eglTerminate(e));
#ifndef HOST_CONTROL
    gbm_device_destroy(g);
    close(fd);
#endif
    puts("PASS cube complete");
    return 0;
}
