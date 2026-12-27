#include "core/save/memory_card.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>
#include <libmc.h>

namespace McBlocking {
template <int Command> void release();

int sceMcGetInfo(int port, int slot, int *type, int *free, int *format) {
    int command, result;
    WaitSema(commandSema);
    while (::sceMcGetInfo(port, slot, type, free, format) != 0) {
        pdistdYieldThread();
    }
    waitForMcCompletion(&command, &result);
    release<sceMcFuncNoCardInfo>();
    return result;
}

template <int Command> void release() { pdistdSignalSema(commandSema); }
template void release<sceMcFuncNoCardInfo>();
}
