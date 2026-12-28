// Fixed 2304x1440 TrueColor Xvfb screen to OneOS shared-frame protocol.
#define _GNU_SOURCE
#include "fb.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>
enum { W=2304,H=1440,N=W*H,OFFSET=160+256*12 };
static volatile sig_atomic_t done;
static void stop(int s){(void)s;done=1;}
static int valid(const uint32_t *p){
    const uint32_t wanted[]={160,7,2,24,W,H,0,0,32,0,32,32,4*W,4,0xff0000,0xff00,0xff,8,256,256,W,H};
    for(size_t i=0;i<sizeof wanted/sizeof *wanted;i++)if(ntohl(p[i])!=wanted[i])return 0;
    return 1;
}
int main(int argc,char **argv){
    if(getuid()==0||argc!=4||(strcmp(argv[3],"once")&&strcmp(argv[3],"stream")))return 64;
    int input=open(argv[1],O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);
    struct stat s;
    if(input<0||fstat(input,&s)||!S_ISREG(s.st_mode)||s.st_uid!=getuid()||
       (s.st_mode&0077)||s.st_size!=OFFSET+4*N)return 65;
    uint32_t *file=mmap(NULL,s.st_size,PROT_READ,MAP_SHARED,input,0);
    if(file==MAP_FAILED||!valid(file))return 66;
    int fd=open(argv[2],O_RDWR|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
    if(fd<0||ftruncate(fd,FB_PIXELS+4*N))return 67;
    struct fb_header *h=mmap(NULL,FB_PIXELS+4*N,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);
    if(h==MAP_FAILED)return 68;
    h->magic=FB_MAGIC;h->width=W;h->height=H;h->stride=W*4;h->format=5;
    uint32_t *dst=(uint32_t*)((char*)h+FB_PIXELS), *src=file+OFFSET/4;
    signal(SIGTERM,stop);signal(SIGINT,stop);
    uint64_t seq=0;
    unsigned idle=0, tick=0; int saving=0;
    struct timespec next;
    if (clock_gettime(CLOCK_MONOTONIC, &next) < 0) return 69;
    do{
        int changed=0;
        for(int i=0;i<N;i++){
            uint32_t c=src[i]|0xff000000u;
            if(dst[i]!=c){dst[i]=c;changed=1;}
        }
        if(changed)__atomic_store_n(&h->seq,++seq,__ATOMIC_RELEASE);
        if(!strcmp(argv[3],"once"))break;
        // Reduce memory bandwidth on static screens. No Android power changes.
        if (changed) idle=0; else if (idle<60) ++idle;
        if (++tick>=30) {
            tick=0;
            saving=access("/run/user/12000/save-power", F_OK)==0;
        }
        next.tv_nsec += idle>=60 ? 50000000 : saving ? 33333333 : 16666667;
        if (next.tv_nsec >= 1000000000) {
            next.tv_sec++;
            next.tv_nsec -= 1000000000;
        }
        struct timespec now;
        if (clock_gettime(CLOCK_MONOTONIC, &now) < 0) return 69;
        if (next.tv_sec < now.tv_sec ||
            (next.tv_sec == now.tv_sec && next.tv_nsec < now.tv_nsec))
            next = now;
        while (!done && clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL) == EINTR) {}
    }while(!done);
    printf("Published %llu X4FB frames\n",(unsigned long long)seq);
    return 0;
}
