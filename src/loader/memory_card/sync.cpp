#include "loader/card_request.h"

// Yield until the pending memory card command has finished.
extern "C" void waitForMcCompletion(int *command, int *result) {
    while (sceMcSync(0, command, result) != 1)
        yieldThread();
}
