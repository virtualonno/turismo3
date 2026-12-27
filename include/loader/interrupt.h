#ifndef LOADER_INTERRUPT_H
#define LOADER_INTERRUPT_H

// Returns whether interrupts were enabled before the call.
extern "C" int disableLoaderInterrupts();

// Enables interrupts again if disableLoaderInterrupts() found them enabled.
static inline void restoreInterrupts(int enabled) {
    if (enabled)
        __asm__ volatile ("ei");
}

#endif
