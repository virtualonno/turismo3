#include "core/save/memory_card.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>
#include <libmc.h>

namespace McBlocking {
template <int Command> void release();

int sceMcFormat(int port, int slot) {
    int command, result;
    WaitSema(commandSema);
    while (::sceMcFormat(port, slot) != 0) {
        pdistdYieldThread();
    }
    waitForMcCompletion(&command, &result);
    release<sceMcFuncNoFormat>();
    return result;
}

template <int Command> void release() { pdistdSignalSema(commandSema); }
template void release<sceMcFuncNoFormat>();
}
