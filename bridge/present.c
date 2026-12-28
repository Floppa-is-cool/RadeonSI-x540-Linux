// SPDX-License-Identifier: MIT
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "fb.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>

enum { W=2304,H=1440,N=W*H };
#define CHECK(c) do { if(!(c)){fprintf(stderr,"FAIL bridge line %d %s\n",__LINE__,#c);return 1;} }while(0)

static int layout(XImage *im)
{
    if(!im)return 0;
    printf("X11 %dx%d depth=%d bpp=%d stride=%d masks=%lx/%lx/%lx\n",
           im->width,im->height,im->depth,im->bits_per_pixel,im->bytes_per_line,
           im->red_mask,im->green_mask,im->blue_mask);
    return im->width==W && im->height==H && im->depth==24 &&
        im->bits_per_pixel==32 && im->bytes_per_line==4*W && im->byte_order==LSBFirst &&
        im->red_mask==0xff0000 && im->green_mask==0xff00 && im->blue_mask==0xff;
}

static int verify(const uint32_t *p,int opaque)
{
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        int col=x/36;
        unsigned expected=((col*7+3)%16<8?0xff0000:0xff00) | (y>=H/2?255:0);
        unsigned got=p[y*W+x];
        if(opaque)expected|=0xff000000;
        else got&=0xffffff;
        if(got!=expected){
            fprintf(stderr,"FAIL %d,%d got=%08x expected=%08x\n",x,y,got,expected);
            return 0;
        }
    }
    return 1;
}

int main(int argc,char **argv)
{
    setbuf(stdout,NULL);
    CHECK(argc==2 && getuid()!=0);
    uint8_t rgba[4096][4];
    CHECK(fread(rgba,1,sizeof rgba,stdin)==sizeof rgba && getchar()==EOF && !ferror(stdin));
    for(int i=0;i<4096;i++){
        int red=(i*7+3)%16<8;
        CHECK(rgba[i][0]==255*red && rgba[i][1]==255*!red &&
              rgba[i][2]==255*(i<2048) && rgba[i][3]==255);
    }
    Display *d=XOpenDisplay(NULL);
    CHECK(d);
    int s=DefaultScreen(d);
    CHECK(DisplayWidth(d,s)==W && DisplayHeight(d,s)==H &&
          DefaultDepth(d,s)==24 && DefaultVisual(d,s)->class==TrueColor);
    Window w=RootWindow(d,s);
    XImage *im=XCreateImage(d,DefaultVisual(d,s),24,ZPixmap,0,calloc(N,4),W,H,32,0);
    CHECK(layout(im) && im->data);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        const uint8_t *v=rgba[(63-y*64/H)*64+x*64/W];
        ((uint32_t*)im->data)[y*W+x]=(v[0]<<16)|(v[1]<<8)|v[2];
    }
    XPutImage(d,w,DefaultGC(d,s),im,0,0,0,0,W,H);
    XSync(d,False);
    XDestroyImage(im);
    im=XGetImage(d,w,0,0,W,H,AllPlanes,ZPixmap);
    CHECK(layout(im) && verify((uint32_t*)im->data,0));
    XDestroyImage(im);
    puts("PASS XGetImage 3317760 pixels");
    CHECK(!chmod("Xvfb_screen0",0600));
    pid_t pid=fork();
    CHECK(pid>=0);
    if(!pid){execl(argv[1],"frames","Xvfb_screen0","fb.bin","once",(char*)NULL);_exit(127);}
    int status;
    CHECK(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
    int fd=open("fb.bin",O_RDONLY|O_NOFOLLOW);
    struct stat st;
    CHECK(fd>=0 && !fstat(fd,&st) && st.st_size==FB_PIXELS+4*N);
    const struct fb_header *h=mmap(NULL,st.st_size,PROT_READ,MAP_PRIVATE,fd,0);
    CHECK(h!=MAP_FAILED && h->magic==FB_MAGIC && h->width==W && h->height==H &&
          h->format==5 && h->stride==4*W && __atomic_load_n(&h->seq,__ATOMIC_ACQUIRE)==1);
    const uint32_t *p=(const uint32_t*)((const char*)h+FB_PIXELS);
    CHECK(verify(p,1));
    XCloseDisplay(d);
    puts("PASS X4FB 3317760 pixels");
    char line[2561];
    for(int i=0;i<2560;i++){
        unsigned c=p[(36*(i/64)+18)*W+36*(i%64)+18];
        line[i]=(c&255)?(c&0xff00?'C':'M'):(c&0xff00?'G':'R');
    }
    line[2560]=0;
    printf("FRAME %s\n",line);
    return 0;
}
