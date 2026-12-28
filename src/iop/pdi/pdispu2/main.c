#include "pdi/pdispu2/pdispu2_internal.h"

ModuleInfo Module = { "PDI_SPU2_Manager", 0x0109 };

extern struct export_table _exp_pdispu2;

static int s_initialized = 0;

int start(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    return pdiSpuModuleInit();
}

int pdiSpuModuleInit(void) {
    RegisterLibraryEntries(&_exp_pdispu2);
    if (!s_initialized) {
        s_initialized = 1;
        pdiSpuInit();
    }
    return RESIDENT_END;
}
