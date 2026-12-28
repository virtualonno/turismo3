#include "iop/loadcore.h"

extern struct export_table _exp_ilink;
extern int sce1394Destroy(void);

#ifdef VERSION_JP
ModuleInfo Module = { "iLINK_Driver", 0x020b };
#else
ModuleInfo Module = { "iLINK_Driver", 0x020d };
#endif

int _start_ilink(void) {
    return RegisterLibraryEntries(&_exp_ilink) != 0;
}

int _stop_ilink(void) {
    while (sce1394Destroy() > 0) {
    }
    return 0;
}

int start(int argc, char *argv[]) {
    return _start_ilink();
}
