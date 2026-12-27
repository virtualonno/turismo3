#include "ee_hw.h"
#include "core/graphics/pgl_display.h"
#include <eekernel.h>
#include <eeregs.h>

/* Reads a performance counter and restarts it from zero. */
#define TAKE_COUNTER(index, count) EE_TAKE_PERF_COUNTER(index, count)

static inline int finishInterrupt() {
    EE_SYNC_L();
    ee_ei();
    return 1;
}

extern "C" {
/* Counts the blank, accumulates the performance counters and wakes the
   threads waiting for a blank or a path. */
int pglVblankHandler(int cause) {
    DisplayState &state = pglDisplay;
    unsigned long cycles, events;
    TAKE_COUNTER(0, cycles);
    TAKE_COUNTER(1, events);
    state.cycles[0] += cycles;
    state.cycles[1] += events;
    state.currentField = (*GS_CSR >> 13) & 1;
    ++pglDisplay.vblankCount;
    if (state.vblankCallback)
        state.vblankCallback((int)pglDisplay.vblankCount);
    WAKE_WAITERS(state.vblankWaiters);
    for (int i = 0; i < 3; ++i)
        WAKE_WAITERS(state.paths[i].waiters);
    return finishInterrupt();
}
}
