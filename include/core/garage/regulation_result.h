#ifndef CORE_GARAGE_REGULATION_RESULT_H
#define CORE_GARAGE_REGULATION_RESULT_H

#include "core/system/virtual_slot.h"

extern "C" const VirtualSlot regulationResultVtable[] __asm__("_vt$16RegurationResult");

/* One flag for each kind of regulation that a car fails. */
struct RegulationCheckResult {
    int flags[7];
    const void *vtable;

    RegulationCheckResult() {
        vtable = regulationResultVtable;
        int i;
        for (i = 6; i >= 0; --i) flags[i] = 0;
    }
    RegulationCheckResult(const RegulationCheckResult &other) {
        vtable = regulationResultVtable;
        int *to = flags;
        int left = 6;
        const int *from;
        for (from = other.flags; left != -1; --left) *to++ = *from++;
    }
    ~RegulationCheckResult() { vtable = regulationResultVtable; }
};

RegulationCheckResult checkRegulations(unsigned long key, void *parts);

#endif
