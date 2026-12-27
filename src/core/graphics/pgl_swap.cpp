#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_display.h"
#include "core/menu/page_manager.h"

/* Waits until the frame has been shown for mode vertical blanks and returns how
   many passed. A negative mode returns 1 at once when the frame is already late,
   and zero only returns the counter. */
int setPageMode(int mode) {
    DisplayState *display = &pglDisplay;
    PglState *pgl = pglContext();
    if (mode == 0)
        return display->vblankCount;
    unsigned long last = display->lastSwap;
    int elapsed;
    if (mode > 0) {
        while (display->vblankCount - last < mode - 1)
            pglWaitVblank();
        pglWaitVblank();
        elapsed = display->vblankCount - last;
    } else {
        last = display->lastSwap;
        unsigned long interval = -mode;
        if (display->vblankCount - last >= interval) {
            elapsed = 1;
        } else {
            while (display->vblankCount - last < interval)
                pglWaitVblank();
            elapsed = 0;
        }
    }
    display->lastSwap = display->vblankCount;
    if (display->interlace == 1)
        pgl->field = display->currentField;
    else
        pgl->field = 0;
    return elapsed;
}
