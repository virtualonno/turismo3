#include "lib/libgcc/tconfig.h"
#include <stddef.h>
#include "lib/libgcc/frame.h"

/* Exception frame registration hooks preserve the loader startup and interrupt paths. */

extern int *frame_table[];

void reg_frame(void) {
    static struct object ob;
    __register_frame_info_table(frame_table, &ob);
}

void dereg_frame(void) {
    __deregister_frame_info(frame_table);
}
