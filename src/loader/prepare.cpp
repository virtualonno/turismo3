#include "loader/display.h"
#include <eeregs.h>

namespace loader {

// Acknowledge VSINT, then wait at most one polling budget for a new edge.
void prepareExec() {
    *GS_CSR = 8;
    int timeout = 240000;
    do {
        if (*GS_CSR & 8)
            break;
    } while (--timeout);
    *GS_CSR = 8;
}

} // namespace loader
