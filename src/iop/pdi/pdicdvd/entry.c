#include "pdi/pdicdvd/pdicdvd_internal.h"

ModuleInfo Module = { "PDI_CDVD_Manager", 0x0105 };

static int s_started = 0;

static int initModule(void);

int start(int argc, char **argv) {
    (void)argc;
    (void)argv;
    return initModule();
}

static int initModule(void) {
    RegisterLibraryEntries(&_exp_pdicdvd);
    if (!s_started) {
        s_started = 1;
        pdiCdvdInit();
    }
    return RESIDENT_END;
}
