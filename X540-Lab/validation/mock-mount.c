// SPDX-License-Identifier: MIT
// Test double loaded only in the unprivileged QEMU test process.
#define _GNU_SOURCE
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
static int ro;
static int count;
uid_t geteuid(void){return 0;}
int access(const char *p, int mode){(void)p;(void)mode;return 0;}
int stat(const char *p, struct stat *s){
    memset(s,0,sizeof *s);
    s->st_ino=strcmp(p,"/")==0?1:2;
    return 0;
}
int lstat(const char *p, struct stat *s){return stat(p,s);}
int statvfs(const char *p, struct statvfs *s){
    (void)p;
    s->f_flag=ST_NOATIME|ST_NODIRATIME;
    if(ro && !getenv("MOCK_WRITABLE"))s->f_flag|=ST_RDONLY;
    return 0;
}
int mount(const char *src,const char *dst,const char *fs,unsigned long flags,const void *data){
    assert(dst && *dst && *dst!='/');
    if(flags&MS_REMOUNT){
        assert(!src && !fs && !data);
        assert(flags==(MS_BIND|MS_REMOUNT|MS_RDONLY|MS_NOSUID|MS_NODEV|MS_NOEXEC|MS_NOATIME|MS_NODIRATIME));
        ro=1;
    }else if(!strcmp(dst,"dev/shm")){
        assert(!strcmp(fs,"tmpfs") && flags==(MS_NOSUID|MS_NODEV));
    }else{
        assert(src && *src=='/' && flags==MS_BIND && !fs && !data);
        ro=0;
    }
    if(++count==atoi(getenv("MOCK_BUSY"))){errno=EBUSY;return -1;}
    return 0;
}
