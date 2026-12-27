#include "core/graphics/pgl_state.h"

/* GS A+D addresses in dirty-bit order. The two drawing contexts share
   values, but use distinct register numbers. */
static unsigned char commonRegisters[] = {
    GS_REG_COLCLAMP, GS_REG_DIMX, GS_REG_DTHE, GS_REG_FOGCOL, GS_REG_PABE,
    GS_REG_PRMODECONT, GS_REG_SCANMSK, GS_REG_TEXA, GS_REG_TEXCLUT, GS_REG_TEXFLUSH
};
static unsigned char context1Registers[] = {
    GS_REG_FRAME_1, GS_REG_XYOFFSET_1, GS_REG_FBA_1, GS_REG_ZBUF_1, GS_REG_SCISSOR_1,
    GS_REG_ALPHA_1, GS_REG_TEST_1, GS_REG_CLAMP_1, GS_REG_TEX2_1, GS_REG_TEX1_1,
    GS_REG_TEX0_1, GS_REG_MIPTBP1_1, GS_REG_MIPTBP2_1
};
static unsigned char context2Registers[] = {
    GS_REG_FRAME_2, GS_REG_XYOFFSET_2, GS_REG_FBA_2, GS_REG_ZBUF_2, GS_REG_SCISSOR_2,
    GS_REG_ALPHA_2, GS_REG_TEST_2, GS_REG_CLAMP_2, GS_REG_TEX2_2, GS_REG_TEX1_2,
    GS_REG_TEX0_2, GS_REG_MIPTBP1_2, GS_REG_MIPTBP2_2
};

extern "C" {
int pglFlushDirtyRegisters(PglState *state, PglRegisterWrite *out) {
    unsigned long mask;
    PglRegisterWrite *p = out;
    unsigned long active = state->dirty & state->enabled;
    if (!active)
        return 0;

    state->dirty &= ~active;
    state->changed |= active;

    mask = active >> 32;
    mask &= 0x3ff;
    if (mask)
        p = pglEmitRegisters(p, mask, commonRegisters, (unsigned long *)&state->colclamp);
    mask = active & 0x1fff;
    if (mask)
        p = pglEmitRegisters(p, mask, context1Registers, (unsigned long *)&state->frame);
    mask = active >> 16;
    mask &= 0x1fff;
    if (mask)
        p = pglEmitRegisters(p, mask, context2Registers, (unsigned long *)&state->frame);
    return p - out;
}
}
