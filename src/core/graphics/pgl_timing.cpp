#include "ee_hw.h"
#include "core/graphics/pgl_display.h"
#include <eekernel.h>
#include <eeregs.h>

#define READ_COUNTER(index, count) EE_READ_PERF_COUNTER(index, count)

/* The vertical blank folds each performance counter into a running total and
   restarts it. If the total changes between the two reads, a blank arrived
   and only the second pair is consistent. */
long shotRandomSeed() {
    unsigned long total = pglDisplay.cycles[0];
    long count;
    READ_COUNTER(0, count);
    unsigned long laterTotal = pglDisplay.cycles[0];
    long laterCount;
    READ_COUNTER(0, laterCount);
    if (total != laterTotal) {
        total = laterTotal;
        count = laterCount;
    }
    return total + count;
}

extern "C" {
long pglEventCount() {
    unsigned long total = pglDisplay.cycles[1];
    long count;
    READ_COUNTER(1, count);
    unsigned long laterTotal = pglDisplay.cycles[1];
    long laterCount;
    READ_COUNTER(1, laterCount);
    if (total != laterTotal) {
        total = laterTotal;
        count = laterCount;
    }
    return total + count;
}

/* Acknowledges VSINT, then polls for the next one within a fixed budget. */
void pglWaitField() {
    *GS_CSR = 8;
    int tries = 240000;
    do {
        if (*GS_CSR & 8)
            break;
    } while (--tries);
    *GS_CSR = 8;
}
}
