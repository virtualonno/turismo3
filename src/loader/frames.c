#include "lib/libgcc/tconfig.h"
#include <stddef.h>
#include "lib/libgcc/frame.h"

/* Exception frame registration hooks for GCC 2.9 collect2 tables.
   frame_table, __CTOR_LIST__, __DTOR_LIST__, and __main_reference are
   synthesized natively by [toolchains.loader.owned_link.collect2]. */

extern int *frame_table[];

void reg_frame(void) {
    static struct object ob;
    __register_frame_info_table(frame_table, &ob);
}

void dereg_frame(void) {
    __deregister_frame_info(frame_table);
}
