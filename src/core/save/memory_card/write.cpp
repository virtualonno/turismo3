#include "core/save/memory_card.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>
#include <libmc.h>

namespace McBlocking {
template <int Command> void release();

int sceMcWrite(int fd, void *buf, int size) {
    int command, result;
    WaitSema(commandSema);
    while (::sceMcWrite(fd, buf, size) != 0) {
        pdistdYieldThread();
    }
    waitForMcCompletion(&command, &result);
    release<sceMcFuncNoWrite>();
    return result;
}

template <int Command> void release() { pdistdSignalSema(commandSema); }
template void release<sceMcFuncNoWrite>();
}
