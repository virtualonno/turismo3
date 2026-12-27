#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_display.h"

extern "C" {
/* Starts both paths of a finished frame; null selects the current one. */
void pglSubmitFrame(PglPacket *packet) {
    DisplayState *display = &pglDisplay;
    PglState *pgl = pglContext();
    if (!packet) {
        packet = pgl->currentPacket;
        if (!packet)
            return;
    }
    pglAcquirePath(1);
    pglAcquirePath(2);
    pglWaitForPath(1);
    pglWaitForPath(2);
    display->gifCount = 0;
    display->drawCount = 0;
    display->drawPending = 0;
    display->vif1Count = 0;
    if (packet->chain[0])
        pglSendChain(1, packet->chain[0]);
    if (packet->chain[1])
        pglSendChain(2, packet->chain[1]);
    pglReleasePath(1);
    pglReleasePath(2);
}
}
