#include "core/graphics/pgl_state.h"

extern "C" {
/* Writes the shadow of each register in the mask with its GS address. */
PglRegisterWrite *pglEmitRegisters(PglRegisterWrite *out, unsigned long mask,
                                   const unsigned char *regs, const unsigned long *values) {
    do {
        unsigned long bit = mask & 1;
        ++values;
        if (bit) {
            unsigned long value = values[-1];
            unsigned long reg = *regs;
            ++out;
            PglRegisterWrite *write = out - 1;
            write->value = value;
            write->reg = reg;
        }
        ++regs;
        mask >>= 1;
    } while (mask);
    return out;
}
}
