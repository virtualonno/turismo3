#include "core/save/memory_card.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>
#include <libmc.h>

namespace McBlocking {
template <int Command> void release();

int sceMcGetEntSpace(int port, int slot, const char *path) {
    int command, result;
    WaitSema(commandSema);
    while (::sceMcGetEntSpace(port, slot, const_cast<char *>(path)) != 0) {
        pdistdYieldThread();
    }
    waitForMcCompletion(&command, &result);
    release<sceMcFuncNoEntSpace>();
    return result;
}

template <int Command> void release() { pdistdSignalSema(commandSema); }
template void release<sceMcFuncNoEntSpace>();
}
