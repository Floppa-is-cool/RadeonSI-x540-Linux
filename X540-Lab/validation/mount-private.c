// SPDX-License-Identifier: MIT
// Called only after unshare --mount --propagation private, before chroot.
// Use explicit bind and per-mount remount operations. Never remount a superblock.
#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

static void fail(const char *op, const char *path)
{
   int err = errno;
   fprintf(stderr, "STOP %s %s errno=%d (%s)\n", op, path, err, strerror(err));
   exit(74);
}

static void bind_path(const char *src, const char *dst, int readonly)
{
   struct stat original, clone;
   if (stat(src, &original)) fail("stat source", src);
   if (lstat(dst, &clone)) fail("stat target", dst);
   if (S_ISLNK(clone.st_mode)) { errno = ELOOP; fail("target", dst); }
   printf("BEGIN bind %s\n", dst);
   if (mount(src, dst, NULL, MS_BIND, NULL)) fail("bind", dst);
   if (stat(dst, &clone)) fail("verify bind", dst);
   if (original.st_dev != clone.st_dev || original.st_ino != clone.st_ino) {
      errno = EXDEV; fail("bind mismatch", dst);
   }
   if (readonly) {
      struct statvfs fs;
      if (statvfs(dst, &fs)) fail("read mount flags", dst);
      unsigned long flags = MS_REMOUNT | MS_BIND | MS_RDONLY | MS_NOSUID | MS_NODEV | MS_NOEXEC;
      if (fs.f_flag & ST_NOATIME) flags |= MS_NOATIME;
      if (fs.f_flag & ST_NODIRATIME) flags |= MS_NODIRATIME;
      if (fs.f_flag & ST_RELATIME) flags |= MS_RELATIME;
      printf("BEGIN read-only bind remount %s flags=%#lx\n", dst, flags);
      if (mount(NULL, dst, NULL, flags, NULL)) fail("read-only bind remount", dst);
      if (statvfs(dst, &fs)) fail("verify mount flags", dst);
      if (!(fs.f_flag & ST_RDONLY)) { errno = EROFS; fail("read-only check", dst); }
   }
   printf("OK %s%s\n", dst, readonly ? " read-only" : "");
}

int main(int argc, char **argv)
{
   setbuf(stdout, NULL);
   if (argc != 5 || geteuid() != 0) return 77;
   const char *node = argv[1], *display = argv[2], *socket = argv[3], *auth = argv[4];
   const char prefix[] = "/dev/dri/renderD";
   if (strncmp(node, prefix, sizeof(prefix)-1) || strlen(node) != sizeof(prefix)+2 ||
       strspn(node+sizeof(prefix)-1,"0123456789") != 3) return 2;
   char target[32];
   if (*socket) {
      if (*display != ':' || !display[1] || strlen(display)>4 ||
          strspn(display+1, "0123456789") != strlen(display+1)) return 2;
      snprintf(target, sizeof(target), "tmp/.X11-unix/X%s", display+1);
   }
   // The current directory must be the private guest root, never Android /.
   struct stat here, host;
   if (stat(".", &here) || stat("/", &host) ||
       (here.st_dev == host.st_dev && here.st_ino == host.st_ino) ||
       access("opt/x540-test/validate", F_OK) || access("../.active", F_OK)) return 77;
   bind_path("/proc", "proc", 1);
   bind_path("/sys", "sys", 1);
   bind_path("/sys/fs/selinux", "sys/fs/selinux", 1);
   puts("BEGIN tmpfs dev/shm");
   if (mount("tmpfs","dev/shm","tmpfs",MS_NOSUID|MS_NODEV,"size=32m,mode=1777"))
      fail("tmpfs","dev/shm");
   const char *devices[] = {"/dev/null","/dev/zero","/dev/random","/dev/urandom",node};
   for (size_t i=0; i<sizeof devices/sizeof devices[0]; i++)
      bind_path(devices[i],devices[i]+1,0);
   if (*socket) bind_path(socket, target, 0);
   if (*auth) bind_path(auth, "tmp/x540.auth", 1);
   return 0;
}
