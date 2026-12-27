#include "core/save/memory_card.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>
#include <libmc.h>

namespace McBlocking {
template <int Command> void release();

int sceMcGetSlotMax(int port) {
    int count;
    WaitSema(commandSema);
    while ((count = ::sceMcGetSlotMax(port)) < 0) {
        pdistdYieldThread();
    }
    release<sceMcFuncSlotMax>();
    return count;
}

template <int Command> void release() { pdistdSignalSema(commandSema); }
template void release<sceMcFuncSlotMax>();
}
