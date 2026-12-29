// SPDX-License-Identifier: MIT
// Bounded X11 EGL check before Gala. No presentation success based on GL strings.
#include <EGL/egl.h>
#include <GL/gl.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <time.h>
#define CHECK(v) do { if(!(v)){fprintf(stderr,"FAIL live EGL line %d %s\n",__LINE__,#v);return 1;} }while(0)
enum {W=2304,H=1440,S=64};
int main(void){
 setbuf(stdout,NULL);
 CHECK(getuid()!=0);
 Display *x=XOpenDisplay(NULL);
 CHECK(x && DefaultDepth(x,0)==24 && DisplayWidth(x,0)==W && DisplayHeight(x,0)==H);
 EGLDisplay d=eglGetDisplay((EGLNativeDisplayType)x);
 CHECK(eglInitialize(d,NULL,NULL) && eglBindAPI(EGL_OPENGL_API));
 EGLint a[]={EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,
             EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};
 EGLConfig configs[128],cfg=NULL;
 EGLint n;
 CHECK(eglChooseConfig(d,a,configs,128,&n));
 for(int i=0;i<n;i++){
   EGLint id,samples;
   CHECK(eglGetConfigAttrib(d,configs[i],EGL_NATIVE_VISUAL_ID,&id));
   CHECK(eglGetConfigAttrib(d,configs[i],EGL_SAMPLES,&samples));
   if((VisualID)id==XVisualIDFromVisual(DefaultVisual(x,0)) && !samples){cfg=configs[i];break;}
 }
 CHECK(cfg);
 Window win=XCreateSimpleWindow(x,DefaultRootWindow(x),0,0,S,S,0,0,0);
 XMapWindow(x,win);XSync(x,False);
 EGLSurface surface=eglCreateWindowSurface(d,cfg,win,NULL);
 EGLContext ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,NULL);
 CHECK(ctx && surface && eglMakeCurrent(d,surface,surface,ctx));
 const char *r=(const char*)glGetString(GL_RENDERER);
 CHECK(r);
 printf("OE_GPU EGL %s\n",r);
#ifdef HOST_CONTROL
 CHECK(strstr(r,"llvmpipe"));
#else
 CHECK(strstr(r,"Samsung Xclipse 540 (experimental) (radeonsi, rembrandt, ACO, DRM 3.49")==r);
#endif
 int fd=open("/tmp/fb/fb.bin",O_RDONLY|O_NOFOLLOW);
 struct stat st;
 CHECK(fd>=0 && !fstat(fd,&st) && st.st_uid==getuid() && st.st_size==4096+W*H*4);
 const uint32_t *p=mmap(NULL,st.st_size,PROT_READ,MAP_SHARED,fd,0);
 CHECK(p!=MAP_FAILED && p[0]==0x42463458 && p[1]==W && p[2]==H && p[3]==W*4 && p[4]==5);
 const uint64_t *seq=(const uint64_t*)(p+8);
 for(int j=0;j<4;j++){
    uint64_t before=__atomic_load_n(seq,__ATOMIC_ACQUIRE);
    int split=8+12*j;
    glViewport(0,0,S,S);
    glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT);
    glColor3f(1,0,0);glRectf(-1,-1,split/32.0f-1,1);
    glFinish();
    CHECK(glGetError()==GL_NO_ERROR && eglSwapBuffers(d,surface));
    XSync(x,False);
    XImage *im=XGetImage(x,win,0,0,S,S,AllPlanes,ZPixmap);
    CHECK(im);
    usleep(250000);
    uint64_t now=__atomic_load_n(seq,__ATOMIC_ACQUIRE);
    CHECK(now>before);
    for(int y=0;y<S;y++)for(int k=0;k<S;k++){
       unsigned want=k<split?0xff0000:0xff;
       CHECK((XGetPixel(im,k,y)&0xffffff)==want);
       CHECK(p[1024+y*W+k]==(0xff000000|want));
    }
    CHECK(now==__atomic_load_n(seq,__ATOMIC_ACQUIRE));
    XDestroyImage(im);
    printf("OE_GPU live frame=%d seq=%llu pixels=4096\n",j,(unsigned long long)now);
 }
 eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
 eglDestroySurface(d,surface);eglDestroyContext(d,ctx);eglTerminate(d);
 XDestroyWindow(x,win);XCloseDisplay(x);
 puts("PASS live EGL X11 X4FB 16384 pixels");
 return 0;
}
