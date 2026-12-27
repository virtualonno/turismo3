#ifndef GT3_CORE_LIB_EELOADFILE_H
#define GT3_CORE_LIB_EELOADFILE_H

#include <sifdev.h>

union IopValue {
    unsigned char byte;
    unsigned short half;
    unsigned int word;
};

struct MemoryRequest {
    unsigned int address;
    int width;
    union IopValue data;
    unsigned char pad0c[20];
};

/* Path loads use the first word for the module argument length.
   ELF loads leave both words alone and send a section name instead
   of module arguments. A buffered module replaces the path with
   an IOP address and uses the second word for its argument length. */
struct LoadRequest {
    union {
        int arglen;
        const void *addr;
    } source;
    int bufferArglen;
    char path[252];
    union {
        char args[252];
        char section[252];
    } payload;
};

union LoaderPacket {
    struct LoadRequest load;
    int moduleResult[2];
    struct MemoryRequest memory;
    union IopValue value;
    sceExecData result;
};

#endif
