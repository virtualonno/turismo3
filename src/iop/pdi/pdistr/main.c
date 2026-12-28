#include "pdi/pdistr/pdistr_internal.h"

ModuleInfo Module = { "PDI_Streaming_service", PDISTR_VERSION };

extern struct export_table _exp_pdistr;

static int s_initialized = 0;

int pdiStrInit(void);

int start(int argc, char *argv[]) {
    return pdiStrInit();
}

int pdiStrInit(void) {
    RegisterLibraryEntries(&_exp_pdistr);
    if (!s_initialized) {
        s_initialized = 1;
#ifdef VERSION_JP
        pdiCreateAndStartThreadSimple(pdiBgmRpcThread, 76, NULL);
        pdiCreateAndStartThreadSimple(pdiMpegRpcThread, 24, NULL);
        pdiCreateAndStartThreadSimple(pdiPipeRpcThread, 95, NULL);
#else
        pdiMpegInit();
        pdiCreateAndStartThreadSimple(pdiBgmRpcThread, 24, NULL);
        pdiCreateAndStartThreadSimple(pdiMpegRpcThread, 76, (void *)0);
        pdiCreateAndStartThreadSimple(pdiMpegRpcThread, 24, (void *)1);
        pdiCreateAndStartThreadSimple(pdiPipeRpcThread, 95, NULL);
#endif
    }
    return RESIDENT_END;
}
