#include "core/save/memory_card.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>
#include <libmc.h>

namespace McBlocking {
template <int Command> void release();

int sceMcRename(int port, int slot, const char *oldName, const char *newName) {
    int command, result;
    WaitSema(commandSema);
    while (::sceMcRename(port, slot, const_cast<char *>(oldName), const_cast<char *>(newName)) != 0) {
        pdistdYieldThread();
    }
    waitForMcCompletion(&command, &result);
    release<sceMcFuncNoRename>();
    return result;
}

template <int Command> void release() { pdistdSignalSema(commandSema); }
template void release<sceMcFuncNoRename>();
}
