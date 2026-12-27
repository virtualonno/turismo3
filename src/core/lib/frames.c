/* Exception frame registration hooks for GCC 2.9 collect2 tables.
   frameTable, __CTOR_LIST__, __DTOR_LIST__, and __main_reference are
   synthesized natively by [toolchain.owned_link.collect2]. */

struct object {
    void *pc_begin;
    void *pc_end;
    void *fde_begin;
    void *fde_array;
    unsigned int count;
    struct object *next;
};

extern void __register_frame_info_table (void *begin, struct object *ob);
extern void * __deregister_frame_info (void *begin);

extern int *frameTable[];

static struct object frameInfo;

void registerFrames(void) {
    __register_frame_info_table(frameTable, &frameInfo);
}

void deregisterFrames(void) {
    __deregister_frame_info(frameTable);
}
