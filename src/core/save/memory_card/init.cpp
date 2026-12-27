#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>
#include <libmc.h>

namespace McBlocking {
int commandSema = -1;
template <int Command> void release();

void sceMcInit() {
    if (commandSema < 0) {
        commandSema = pdistdCreateSema(1);
        WaitSema(commandSema);
        while (::sceMcInit() != 0) {
            pdistdYieldThread();
        }
        release<0>();
    }
}

template <int Command> void release() { pdistdSignalSema(commandSema); }
template void release<0>();
}
