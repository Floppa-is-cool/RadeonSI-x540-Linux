// SPDX-License-Identifier: MIT
// Host reference only. No DRM access, no Android build.
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL line=%d %s\n",__LINE__,#x); exit(1);} } while(0)
enum { N=64, SCALE=6, W=N*SCALE };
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
    glDepthFunc(getenv("INJECT_DEPTH") ? GL_ALWAYS : GL_LESS);
    glDrawArrays(GL_TRIANGLES,6,24); // nearer faces first, rear faces last
    GLsync fence=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
    CHECK(fence);
    GLenum r=glClientWaitSync(fence,GL_SYNC_FLUSH_COMMANDS_BIT,2000000000ULL);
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
static void verify(int frame,int c,int s)
{
    glReadPixels(0,0,N,N,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    CHECK(glGetError()==GL_NO_ERROR);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        // Projected silhouette and seam in tenths of a pixel.
        int u=10*x+5-320;
        unsigned expected=0x0000ff;
        if(y>=18 && y<54 && abs(u)<36*(c+s))
            expected=u<36*(s-c) ? 0x00ffff : 0xff0000;
        if(rgb(x,y)!=expected || rgba[y][x][3]!=255){
            fprintf(stderr,"FAIL depth frame=%d xy=%d,%d got=%06x want=%06x\n",
                    frame,x,y,rgb(x,y),expected);
            exit(1);
        }
    }
    printf("PASS host depth frame=%d pixels=4096\n",frame);
}
static void present(Display *d,Window w,int frame)
{
    int screen=DefaultScreen(d);
    XImage *im=XCreateImage(d,DefaultVisual(d,screen),24,ZPixmap,0,NULL,W,W,32,0);
    CHECK(im && im->red_mask==0xff0000 && im->green_mask==0xff00 && im->blue_mask==255);
    im->data=calloc(W,im->bytes_per_line);
    CHECK(im->data);
    for(int y=0;y<W;y++)for(int x=0;x<W;x++)
        XPutPixel(im,x,y,rgb(x/SCALE,N-1-y/SCALE));
    if(getenv("INJECT_X11"))XPutPixel(im,W-1,W-1,0);
    XPutImage(d,w,DefaultGC(d,screen),im,0,0,0,0,W,W);
    XDestroyImage(im);
    XSync(d,False);
    XImage *copy=XGetImage(d,w,0,0,W,W,AllPlanes,ZPixmap);
    CHECK(copy);
    for(int y=0;y<W;y++)for(int x=0;x<W;x++)
        if((XGetPixel(copy,x,y)&0xffffff)!=rgb(x/SCALE,N-1-y/SCALE)){
            fprintf(stderr,"FAIL X11 frame=%d xy=%d,%d\n",frame,x,y);
            exit(1);
        }
    XDestroyImage(copy);
    printf("PASS host X11 frame=%d pixels=%d\n",frame,W*W);
}
int main(void)
{
    setbuf(stdout,NULL);
    EGLDisplay e=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,NULL,NULL);
    CHECK(eglInitialize(e,NULL,NULL) && eglBindAPI(EGL_OPENGL_API));
    const EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
    EGLContext ctx=eglCreateContext(e,EGL_NO_CONFIG_KHR,EGL_NO_CONTEXT,attr);
    CHECK(ctx!=EGL_NO_CONTEXT && eglMakeCurrent(e,EGL_NO_SURFACE,EGL_NO_SURFACE,ctx));
    CHECK(strstr((const char*)glGetString(GL_RENDERER),"llvmpipe"));
    puts("HOST CONTROL ONLY llvmpipe and private Xvfb");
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
    Display *d=NULL;
    Window w=0;
    const int angles[][2]={{5,0},{4,3},{3,4},{0,5}};
    for(int i=0;i<4;i++){
        draw(rot,angles[i][0],angles[i][1]);
        verify(i,angles[i][0],angles[i][1]);
        if(!d){
            d=XOpenDisplay(NULL);
            CHECK(d && DefaultDepth(d,DefaultScreen(d))==24);
            w=XCreateSimpleWindow(d,DefaultRootWindow(d),0,0,W,W,0,0,0);
            XMapWindow(d,w);
        }
        present(d,w,i);
    }
    XDestroyWindow(d,w);
    XCloseDisplay(d);
    CHECK(eglMakeCurrent(e,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));
    CHECK(eglDestroyContext(e,ctx) && eglTerminate(e));
    return 0;
}
