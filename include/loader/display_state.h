#ifndef LOADER_DISPLAY_STATE_H
#define LOADER_DISPLAY_STATE_H

#include "loader/display.h"

// State shared by the drawing half and the interrupt half of the display code.
namespace Display {

extern Controller controller;
extern volatile unsigned int *dmaChannels[3];

// VU1 is decoded in place before upload; VU0 is ready to copy.
extern unsigned char microcode[15784];
extern unsigned char vu0Microcode[920];

// Common registers, then the two banks of drawing registers.
static const Register allRegisters = 0x03ff1fff1fffULL;

/* Each GIF command consumes one quadword. */
#define GIF_SET64(out, val, addr) do { \
        RegisterWrite *p = (out); \
        p->value = (val); \
        p->reg = (addr); \
    } while (0)
#define GIF_SET32(out, low, high, addr) do { \
        RegisterWrite *p = (out); \
        p->word[0] = (low); \
        p->word[1] = (high); \
        p->reg = (addr); \
    } while (0)

}

int packExponent(float value);
float raiseToPacked(int exponent, float base);

#endif
