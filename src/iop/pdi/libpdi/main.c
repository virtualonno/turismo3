#include "iop/libpdi.h"

ModuleInfo Module = { "PDI_Library", 0x010a };

extern struct export_table _exp_libpdi;
extern void pdiSifInit(void);

static int s_initialized = 0;

int pdiInit(void);

int start(int argc, char *argv[]) {
    return pdiInit();
}

int pdiInit(void) {
    RegisterLibraryEntries(&_exp_libpdi);
    if (!s_initialized) {
        s_initialized = 1;
        pdiSifInit();
        pdiSetMemoryDebug(0);
    }
    return RESIDENT_END;
}
