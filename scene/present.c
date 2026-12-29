// SPDX-License-Identifier: MIT
// Private Xvfb replay derived from bridge/present.c. Never opens DRM.
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "fb.h"
#include "pattern.h"
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>

enum { W=2304,H=1440,SCALE=22,LEFT=(W-N*SCALE)/2,TOP=(H-N*SCALE)/2 };
#define CHECK(c) do { if(!(c)){fprintf(stderr,"FAIL window line %d %s\n",__LINE__,#c);exit(1);} }while(0)
static unsigned char capture[POSES][N][N][4];

static void layout(XImage *im)
{
    CHECK(im);
    printf("X11 %dx%d depth=%d bpp=%d stride=%d masks=%lx/%lx/%lx\n",
           im->width,im->height,im->depth,im->bits_per_pixel,im->bytes_per_line,
           im->red_mask,im->green_mask,im->blue_mask);
    CHECK(im->width==W && im->height==H && im->depth==24 &&
          im->bits_per_pixel==32 && im->bytes_per_line==4*W && im->byte_order==LSBFirst &&
          im->red_mask==0xff0000 && im->green_mask==0xff00 && im->blue_mask==0xff);
}

// Different margins on each side reveal cropping and stale or inverted frames.
static unsigned margin(int x,int y,int frame)
{
    return (y<TOP ? 0x735b30 : y>=H-TOP ? 0x2d594d :
            x<LEFT ? 0x163a58 : 0x3f2952) + frame;
}
static void verify(const uint32_t *p,int frame,int opaque)
{
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        unsigned want=margin(x,y,frame);
        if(x>=LEFT && x<W-LEFT && y>=TOP && y<H-TOP)
            want=reference(frame,(x-LEFT)/SCALE,N-1-(y-TOP)/SCALE);
        unsigned got=p[y*W+x];
        if(opaque)want|=0xff000000;
        else got&=0xffffff;
        if(got!=want){
            fprintf(stderr,"FAIL %s frame=%d xy=%d,%d got=%08x expected=%08x\n",
                    opaque?"X4FB":"XGetImage",frame,x,y,got,want);
            exit(1);
        }
    }
    printf("PASS %s frame=%d pixels=%d\n",opaque?"X4FB":"XGetImage",frame,W*H);
}

static void check_fb(const char *frames,int frame)
{
    pid_t pid=fork();
    CHECK(pid>=0);
    if(!pid){execl(frames,"frames","Xvfb_screen0","fb.bin","once",(char*)NULL);_exit(127);}
    int status;
    CHECK(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
    int fd=open("fb.bin",O_RDONLY|O_NOFOLLOW);
    struct stat st;
    CHECK(fd>=0 && !fstat(fd,&st) && st.st_size==FB_PIXELS+4*W*H);
    const struct fb_header *h=mmap(NULL,st.st_size,PROT_READ,MAP_PRIVATE,fd,0);
    CHECK(h!=MAP_FAILED && h->magic==FB_MAGIC && h->width==W && h->height==H &&
          h->format==5 && h->stride==4*W && __atomic_load_n(&h->seq,__ATOMIC_ACQUIRE)==1);
    const uint32_t *p=(const uint32_t*)((const char*)h+FB_PIXELS);
    verify(p,frame,1);
    char line[N*N+1];
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        uint32_t c=p[(TOP+y*SCALE+SCALE/2)*W+LEFT+x*SCALE+SCALE/2]&0xffffff;
        line[y*N+x]=c==0xff0000?'R':c==0xffff?'C':'B';
    }
    line[N*N]=0;
    CHECK(!munmap((void*)h,st.st_size) && !close(fd) && !unlink("fb.bin"));
    printf("FRAME %d %s\n",frame,line);
}

int main(int argc,char **argv)
{
    setbuf(stdout,NULL);
    CHECK(argc==2 && getuid()!=0);
    CHECK(fread(capture,1,sizeof capture,stdin)==sizeof capture && getchar()==EOF && !ferror(stdin));
    for(int i=0;i<POSES;i++)for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        const unsigned char *v=capture[i][y][x];
        CHECK(((unsigned)v[0]<<16 | (unsigned)v[1]<<8 | v[2])==reference(i,x,y) && v[3]==255);
    }
    puts("PASS source frames=4 bytes=65536");
    Display *d=XOpenDisplay(NULL);
    CHECK(d);
    int s=DefaultScreen(d);
    CHECK(DisplayWidth(d,s)==W && DisplayHeight(d,s)==H &&
          DefaultDepth(d,s)==24 && DefaultVisual(d,s)->class==TrueColor);
    Window w=XCreateSimpleWindow(d,RootWindow(d,s),0,0,W,H,0,0,0);
    XMapWindow(d,w);
    CHECK(!chmod("Xvfb_screen0",0600));
    for(int i=0;i<POSES;i++){
        printf("BEGIN window frame=%d\n",i);
        XImage *im=XCreateImage(d,DefaultVisual(d,s),24,ZPixmap,0,calloc(W*H,4),W,H,32,0);
        layout(im);
        CHECK(im->data);
        uint32_t *pixels=(uint32_t*)im->data;
        for(int y=0;y<H;y++)for(int x=0;x<W;x++)pixels[y*W+x]=margin(x,y,i);
        for(int y=0;y<N*SCALE;y++)for(int x=0;x<N*SCALE;x++){
            const unsigned char *v=capture[i][N-1-y/SCALE][x/SCALE];
            pixels[(TOP+y)*W+LEFT+x]=(v[0]<<16)|(v[1]<<8)|v[2];
        }
#ifdef HOST_CONTROL
        if(getenv("INJECT_X11"))pixels[W*H-1]^=1;
#endif
        XPutImage(d,w,DefaultGC(d,s),im,0,0,0,0,W,H);
        XSync(d,False);
        XDestroyImage(im);
        im=XGetImage(d,w,0,0,W,H,AllPlanes,ZPixmap);
        layout(im);
        verify((uint32_t*)im->data,i,0);
        XDestroyImage(im);
        check_fb(argv[1],i);
    }
    XDestroyWindow(d,w);
    XCloseDisplay(d);
    puts("PASS window complete");
    return 0;
}
