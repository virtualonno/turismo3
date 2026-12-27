#include "core/save/memory_card.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>
#include <libmc.h>

namespace McBlocking {
template <int Command> void release();

int sceMcSetFileInfo(int port, int slot, const char *path, unsigned char *info, int flags) {
    int command, result;
    WaitSema(commandSema);
    while (::sceMcSetFileInfo(port, slot, const_cast<char *>(path), info, flags) != 0) {
        pdistdYieldThread();
    }
    waitForMcCompletion(&command, &result);
    release<sceMcFuncNoFileInfo>();
    return result;
}

template <int Command> void release() { pdistdSignalSema(commandSema); }
template void release<sceMcFuncNoFileInfo>();
}
