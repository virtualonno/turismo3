#include "core/save/memory_card.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>
#include <libmc.h>

namespace McBlocking {
template <int Command> void release();

int sceMcGetDir(int port, int slot, const char *path, int mode, int maxEnt, sceMcTblGetDir *table) {
    int command, result;
    WaitSema(commandSema);
    while (::sceMcGetDir(port, slot, const_cast<char *>(path), mode, maxEnt, table) != 0) {
        pdistdYieldThread();
    }
    waitForMcCompletion(&command, &result);
    release<sceMcFuncNoGetDir>();
    return result;
}

template <int Command> void release() { pdistdSignalSema(commandSema); }
template void release<sceMcFuncNoGetDir>();
}
