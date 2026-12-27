#include "core/save/memory_card.h"
#include "core/system/pdi_client_rpc.h"
#include <libmc.h>

extern "C" void waitForMcCompletion(int *command, int *result) {
    while (sceMcSync(0, command, result) != 1) {
        pdistdYieldThread();
    }
}
