// SPDX-License-Identifier: MIT
// Refuse indirect, missing or different providers before loading OpenGL.
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <unistd.h>
#include <xcb/dri3.h>
#include <xcb/present.h>
#include <xcb/xcbext.h>

int main(int argc, char **argv)
{
   if (argc != 2) return 2;
   int screen = 0, rc = 78;
   xcb_connection_t *c = xcb_connect(NULL, &screen);
   if (xcb_connection_has_error(c)) {
      fprintf(stderr, "Cannot connect to local X server, check socket and authorization\n");
      goto done;
   }
   xcb_screen_iterator_t it = xcb_setup_roots_iterator(xcb_get_setup(c));
   while (screen-- > 0 && it.rem) xcb_screen_next(&it);
   if (!it.rem) goto done;
   xcb_extension_t *ext[] = { &xcb_dri3_id, &xcb_present_id };
   for (unsigned i = 0; i < 2; i++) {
      const xcb_query_extension_reply_t *r = xcb_get_extension_data(c, ext[i]);
      if (!r || !r->present) {
         fprintf(stderr, "Missing X11 extension %s\n", ext[i]->name);
         goto done;
      }
   }
   xcb_generic_error_t *e = NULL;
   xcb_dri3_open_reply_t *r = xcb_dri3_open_reply(c, xcb_dri3_open(c, it.data->root, 0), &e);
   if (!r || e || r->nfd != 1) {
      fprintf(stderr, "DRI3 Open failed, error=%d fds=%d\n", e ? e->error_code : -1, r ? r->nfd : 0);
   } else {
      int *fd = xcb_dri3_open_reply_fds(c, r);
      struct stat a, b;
      if (fd && !fstat(*fd, &a) && !stat(argv[1], &b) &&
          S_ISCHR(a.st_mode) && S_ISCHR(b.st_mode) && a.st_rdev == b.st_rdev) {
         printf("DRI3 provider matched %s (%u:%u)\n", argv[1], major(a.st_rdev), minor(a.st_rdev));
         rc = 0;
      } else {
         fprintf(stderr, "DRI3 provider does not match %s\n", argv[1]);
      }
      if (fd) close(*fd);
   }
   free(r);
   free(e);
done:
   xcb_disconnect(c);
   return rc;
}
