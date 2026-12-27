#include "loader/display.h"

namespace Display {

RegisterWrite *emitRegisterList(RegisterWrite *out, Register mask,
                                const unsigned char *regs, const Register *values) {
    do {
        Register bit = mask & 1;
        ++values;
        if (bit) {
            Register value = values[-1];
            Register reg = *regs;
            ++out;
            RegisterWrite *pair = out - 1;
            pair->value = value;
            pair->reg = reg;
        }
        ++regs;
        mask >>= 1;
    } while (mask);
    return out;
}

} // namespace Display
