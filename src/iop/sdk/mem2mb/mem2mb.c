#include "iop/loadcore.h"
#include "iop/stdio.h"
#include "iop/sysmem.h"

#define BOOTMODE_BOARDINF       6
#define BOARDINF_TOOL_8MB       0x0061

#define SYSMEM_VERSION_1_1      0x0101
#define IOP_MEM_LIMIT_8MB       0x007fff00
#define IOP_MEM_LIMIT_2MB       0x00200000

static struct libhead sysmem_lib = {
    NULL,
    NULL,
    SYSMEM_VERSION_1_1,
    0,
    "sysmem"
};

int start(void)
{
    u_short *bootmode;
    void *entry;
    u_int *memsize;

    bootmode = QueryBootMode(BOOTMODE_BOARDINF);
    if (bootmode == NULL || *bootmode != BOARDINF_TOOL_8MB) {
        printf("mem2MBpre: Unknown hardware\n");
        return NO_RESIDENT_END;
    }

    entry = QueryLibraryEntryTable(&sysmem_lib);
    if (entry == NULL || ((struct libhead *)entry - 1)->version != SYSMEM_VERSION_1_1) {
        printf("mem2MBpre: Unknown system software\n");
        return NO_RESIDENT_END;
    }

    memsize = QuerySysMemInternal();
    if (*memsize == IOP_MEM_LIMIT_8MB) {
        printf("mem2MBpre: Memory limit was changed 8MB to 2MB\n");
        *memsize = IOP_MEM_LIMIT_2MB;
    } else {
        printf("mem2MBpre: do nothing\n");
    }

    return NO_RESIDENT_END;
}
