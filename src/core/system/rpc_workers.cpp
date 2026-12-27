#include "ee_hw.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>

namespace pdistd {
extern int fileSema;
void unlockFileIO() { pdistdSignalSema(fileSema); }
}

int haltDebugger() {
    ee_break();
    return 0;
}

// CORE handles raise (including abort's SIGABRT) with a debugger trap.
extern "C" int raise(int) {
    ee_break();
    return 0;
}

void printString(const char *text) { scePrintf("%s", text); }
