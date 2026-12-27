#include "core/save/memory_card.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>
#include <libmc.h>

namespace McBlocking {
template <int Command> void release();

int sceMcSeek(int fd, int offset, int origin) {
    int command, result;
    WaitSema(commandSema);
    while (::sceMcSeek(fd, offset, origin) != 0) {
        pdistdYieldThread();
    }
    waitForMcCompletion(&command, &result);
    release<sceMcFuncNoSeek>();
    return result;
}

template <int Command> void release() { pdistdSignalSema(commandSema); }
template void release<sceMcFuncNoSeek>();
}
