// SPDX-License-Identifier: MIT
#define GL_GLEXT_PROTOTYPES 1
#include <GL/glx.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <gbm.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

#define REQUIRE(x) do { printf("BEGIN %s\n",#x); if(!(x)){fprintf(stderr,"FAIL line %d %s (EGL=%#x errno=%d)\n",__LINE__,#x,eglGetError(),errno);exit(1);} } while(0)
static GLuint shader(GLenum type,const char *src)
{
 GLuint s=glCreateShader(type);
 glShaderSource(s,1,&src,NULL);
 puts("BEGIN glCompileShader");
 glCompileShader(s);
 GLint ok=0;
 glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
 if(!ok){
  char msg[2048]={0};
  glGetShaderInfoLog(s,sizeof msg,NULL,msg);
  fprintf(stderr,"Shader %x: %s\n",type,msg);
  exit(1);
 }
 return s;
}
static int native(const char *r)
{
 const char prefix[]="Samsung Xclipse 540 (experimental) (radeonsi, rembrandt, ACO, DRM 3.49";
 return r && !strncmp(r,prefix,sizeof prefix-1);
}
#include <pthread.h>
static int threaded;
static void *upload(void *map)
{
 volatile float *values=map;
 for(int i=0;i<16;i++)values[i]=(float)((i*7+3)%16);
#ifdef __aarch64__
 __asm__ volatile("dsb sy" ::: "memory");
#endif
 return NULL;
}
enum phase { UPLOAD, CLEAR, DRAW };
static void expected(enum phase phase, int i, unsigned char *v)
{
 if(phase==UPLOAD){
  v[0]=(i%64)*4;v[1]=(i/64)*4;v[2]=(i*37)&255;v[3]=255;
 }else if(phase==CLEAR){
  v[0]=0;v[1]=0;v[2]=255;v[3]=255;
 }else{
  int left=threaded ? (i*7+3)%16<8 : i%64<32;
  v[0]=255*left;v[1]=255*!left;v[2]=255*(threaded && i<2048);v[3]=255;
 }
}

static void check_pixels(enum phase phase)
{
 const char *name=phase==UPLOAD?"upload":phase==CLEAR?"clear":"draw";
 printf("BEGIN %s fence\n",name);
 REQUIRE(glGetError()==GL_NO_ERROR);
 GLsync fence=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
 REQUIRE(fence);
 GLenum status=glClientWaitSync(fence,GL_SYNC_FLUSH_COMMANDS_BIT,5000000000ULL);
 printf("%s fence result=%#x\n",phase==DRAW?"GL":name,status);
 REQUIRE(status==GL_ALREADY_SIGNALED || status==GL_CONDITION_SATISFIED);
 glDeleteSync(fence);
 unsigned char pixels[4096][4];
 memset(pixels,0xa5,sizeof pixels);
 printf("BEGIN %s glReadPixels RGBA8\n",name);
 glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
 REQUIRE(glGetError()==GL_NO_ERROR);
#ifdef HOST_CONTROL
 const char *fault=getenv("INJECT");
 if(fault && !strcmp(fault,name))memset(pixels[4095],0,4);
#endif
 unsigned bad=0,zero=0,blue=0,red=0,green=0,sentinel=0;
 for(int i=0;i<4096;i++){
  unsigned char want[4],*v=pixels[i];
  expected(phase,i,want);
  zero+=!(v[0]|v[1]|v[2]|v[3]);
  blue+=v[0]==0&&v[1]==0&&v[2]==255&&v[3]==255;
  red+=v[0]==255&&v[1]==0&&v[2]==0&&v[3]==255;
  green+=v[0]==0&&v[1]==255&&v[2]==0&&v[3]==255;
  sentinel+=v[0]==165&&v[1]==165&&v[2]==165&&v[3]==165;
  if(memcmp(v,want,4) && bad++==0)
   printf("FAIL %s (%d,%d) RGBA %u %u %u %u expected %u %u %u %u\n",
          name,i%64,i/64,v[0],v[1],v[2],v[3],want[0],want[1],want[2],want[3]);
  if(i==0||i==31||i==32||i==2080||i==4095)
   printf("%s (%d,%d)=%u,%u,%u,%u\n",name,i%64,i/64,v[0],v[1],v[2],v[3]);
 }
 printf("%s mismatch=%u zero=%u sentinel=%u blue=%u red=%u green=%u\n",
        name,bad,zero,sentinel,blue,red,green);
 if(bad)exit(1);
#ifdef SAVE_WORKER
 if(threaded && phase==DRAW){
  int fd=open("worker.rgba",O_CREAT|O_EXCL|O_WRONLY|O_NOFOLLOW,0600);
  REQUIRE(fd>=0);
  REQUIRE(write(fd,pixels,sizeof pixels)==sizeof pixels);
  REQUIRE(!close(fd));
  puts("PASS captured worker RGBA");
 }
#endif
 printf("PASS %s 4096 pixels\n",name);
}

static void upload_control(void)
{
 unsigned char pattern[4096][4];
 for(int i=0;i<4096;i++)expected(UPLOAD,i,pattern[i]);
 GLuint tex;
 glGenTextures(1,&tex);
 glBindTexture(GL_TEXTURE_2D,tex);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,pattern);
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
 REQUIRE(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 check_pixels(UPLOAD);
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,0,0);
 glDeleteTextures(1,&tex);
}

static void draw(int window)
{
 const char *r=(const char*)glGetString(GL_RENDERER);
 REQUIRE(r);
 printf("GL_RENDERER=%s\nGL_VENDOR=%s GL_VERSION=%s\n",r,glGetString(GL_VENDOR),glGetString(GL_VERSION));
#ifdef HOST_CONTROL
 REQUIRE(!native(r) && strstr(r,"llvmpipe"));
 puts("HOST CONTROL ONLY: software correctly rejected by native predicate");
#else
 REQUIRE(native(r));
#endif
 if(!window){
  GLuint fb,rb;
  glGenFramebuffers(1,&fb);
  glBindFramebuffer(GL_FRAMEBUFFER,fb);
  upload_control();
  glGenRenderbuffers(1,&rb);
  glBindRenderbuffer(GL_RENDERBUFFER,rb);
  glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,64,64);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb);
  REQUIRE(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 }
 GLuint vao;
 glGenVertexArrays(1,&vao);
 glBindVertexArray(vao);
 GLuint p=glCreateProgram();
 glAttachShader(p,shader(GL_VERTEX_SHADER,"#version 330 core\n"
  "void main(){vec2 v=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(2*v-1,0,1);}"));
 glAttachShader(p,shader(GL_FRAGMENT_SHADER,threaded ?
  "#version 330 core\nlayout(std140) uniform Data { vec4 v[4]; }; out vec4 c;"
  "void main(){int i=int(gl_FragCoord.x)%16;float x=v[i/4][i%4];"
  "c=vec4(x<8.?1.:0.,x>=8.?1.:0.,gl_FragCoord.y<32.?1.:0.,1.);}" :
  "#version 330 core\n"
  "out vec4 c; void main(){c=gl_FragCoord.x<32.?vec4(1,0,0,1):vec4(0,1,0,1);}"));
 puts("BEGIN glLinkProgram");
 glLinkProgram(p);
 GLint ok=0;
 glGetProgramiv(p,GL_LINK_STATUS,&ok);
 if(!ok){
  char msg[2048]={0};
  glGetProgramInfoLog(p,sizeof msg,NULL,msg);
  fprintf(stderr,"Link: %s\n",msg);
  exit(1);
 }
 puts("GLSL 330 compiled and linked");
 glUseProgram(p);
 if(threaded){
  GLuint ubo;
  glGenBuffers(1,&ubo);
  glBindBuffer(GL_UNIFORM_BUFFER,ubo);
  glBufferData(GL_UNIFORM_BUFFER,64,NULL,GL_STREAM_DRAW);
  void *map=glMapBufferRange(GL_UNIFORM_BUFFER,0,64,GL_MAP_WRITE_BIT|GL_MAP_INVALIDATE_BUFFER_BIT);
  REQUIRE(map);
  pthread_t producer;
  REQUIRE(!pthread_create(&producer,NULL,upload,map));
  REQUIRE(!pthread_join(producer,NULL));
  REQUIRE(glUnmapBuffer(GL_UNIFORM_BUFFER));
  GLuint block=glGetUniformBlockIndex(p,"Data");
  REQUIRE(block!=GL_INVALID_INDEX);
  glUniformBlockBinding(p,block,0);
  glBindBufferBase(GL_UNIFORM_BUFFER,0,ubo);
  REQUIRE(glGetError()==GL_NO_ERROR);
 }
 glViewport(0,0,64,64);
 glClearColor(0,0,1,1);
 glClear(GL_COLOR_BUFFER_BIT);
 if(!window)check_pixels(CLEAR);
 puts("BEGIN glDrawArrays");
 glDrawArrays(GL_TRIANGLES,0,3);
 check_pixels(DRAW);
 puts("4096 pixels correct");
 if(threaded)puts("PASS worker UBO and two-axis readback");
}
static void present(void)
{
 Display *d=XOpenDisplay(NULL);
 REQUIRE(d);
 int a[]={GLX_RGBA,GLX_DOUBLEBUFFER,GLX_RED_SIZE,8,GLX_GREEN_SIZE,8,GLX_BLUE_SIZE,8,None};
 XVisualInfo *v=glXChooseVisual(d,DefaultScreen(d),a);
 REQUIRE(v);
 Window root=RootWindow(d,v->screen);
 XSetWindowAttributes w={.colormap=XCreateColormap(d,root,v->visual,AllocNone),.override_redirect=True};
 Window win=XCreateWindow(d,root,0,0,64,64,0,v->depth,InputOutput,v->visual,CWColormap|CWOverrideRedirect,&w);
 XMapRaised(d,win);
 XSync(d,False);
 GLXContext c=glXCreateContext(d,v,NULL,True);
 REQUIRE(c && glXIsDirect(d,c) && glXMakeCurrent(d,win,c));
 draw(1);
 puts("BEGIN glXSwapBuffers");
 glXSwapBuffers(d,win);
 glXWaitGL();
 int verified=0;
 for(int i=0;i<50 && !verified;i++){
  XImage *img=XGetImage(d,win,0,0,64,64,AllPlanes,ZPixmap);
  REQUIRE(img);
  unsigned long rgb=v->red_mask|v->green_mask|v->blue_mask;
  verified=(XGetPixel(img,8,32)&rgb)==v->red_mask && (XGetPixel(img,56,32)&rgb)==v->green_mask;
  XDestroyImage(img);
  if(!verified)usleep(20000);
 }
 REQUIRE(verified);
 puts("GLX swap and XGetImage verified");
 glXMakeCurrent(d,None,NULL);
 glXDestroyContext(d,c);
 XDestroyWindow(d,win);
 XFree(v);
 XCloseDisplay(d);
}
int main(int argc,char **argv)
{
 setbuf(stdout,NULL);
 if(argc==2 && !strcmp(argv[1],"x11")){present();return 0;}
 threaded=argc==3 && !strcmp(argv[2],"threads");
 if(argc!=2 && !threaded)return 2;
#ifdef HOST_CONTROL
 EGLDisplay d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,NULL,NULL);
#else
 int fd=open(argv[1],O_RDWR|O_CLOEXEC);
 REQUIRE(fd>=0);
 puts("BEGIN struct gbm_device *g=gbm_create_device");
 struct gbm_device *g=gbm_create_device(fd);
 REQUIRE(g);
 printf("GBM backend=%s\n",gbm_device_get_backend_name(g));
 EGLDisplay d=eglGetPlatformDisplay(EGL_PLATFORM_GBM_KHR,g,NULL);
#endif
 REQUIRE(d!=EGL_NO_DISPLAY && eglInitialize(d,NULL,NULL));
 REQUIRE(eglBindAPI(EGL_OPENGL_API));
 EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
 EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
 puts("BEGIN EGLContext c=eglCreateContext");
 EGLContext c=eglCreateContext(d,EGL_NO_CONFIG_KHR,EGL_NO_CONTEXT,attr);
 REQUIRE(c!=EGL_NO_CONTEXT);
 REQUIRE(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,c));
 draw(0);
 eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
 eglDestroyContext(d,c);
 eglTerminate(d);
#ifndef HOST_CONTROL
 gbm_device_destroy(g);close(fd);
#endif
 return 0;
}
