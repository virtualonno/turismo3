#include "ee_hw.h"
#include "core/movie/block_prediction.h"
#include <eetypes.h>

/* Half-pel motion compensation. Samples widen to halfwords, so one quadword
 * of prediction needs a left and a right half until they are packed again. */

#define LOAD_UNALIGNED(reg, base, offset) EE_LDR_LDL_OFF(reg, base, offset)
#define LOAD_QUAD(reg, base, offset) EE_LQ_OFF(reg, base, offset)
#define STORE_QUAD(reg, base, offset) EE_SQ_OFF(reg, base, offset)
#define JOIN(out, high, low) EE_PCPYLD(out, high, low)
#define WIDEN_LOW(out, in) EE_PEXTLB(out, zero, in)
#define WIDEN_HIGH(out, in) EE_PEXTUB(out, zero, in)
#define ADD(out, a, b) EE_PADDH(out, a, b)
#define GREATER(out, a, b) EE_PCGTH(out, a, b)
#define SHIFT_RIGHT(out, in, bits) EE_PSRLH(out, in, bits)
#define PACK(out, high, low) EE_PPACB(out, high, low)

#define ROUND_HALF ((u_long128)0x00010001000100010001000100010001)
#define ROUND_QUARTER ((u_long128)0x00020002000200020002000200020002)

/* Unaligned quadword, joined through a scratch register. */
#define LOAD_UNALIGNED_QUAD(out, scratch, base, low, high) \
    LOAD_UNALIGNED(out, base, low); \
    LOAD_UNALIGNED(scratch, base, high); \
    JOIN(out, scratch, out)

/* Bidirectional average, rounded half up for non-negative sums. */
#define ROUND_AVERAGE(left, right, a, b) \
    GREATER(a, left, negative); \
    GREATER(b, right, negative); \
    SHIFT_RIGHT(a, a, 15); \
    SHIFT_RIGHT(b, b, 15); \
    ADD(left, left, a); \
    ADD(right, right, b); \
    SHIFT_RIGHT(left, left, 1); \
    SHIFT_RIGHT(right, right, 1)

#define SUM_PAIR(left, right, a, b) \
    WIDEN_LOW(a, left); \
    WIDEN_HIGH(b, left); \
    WIDEN_LOW(left, right); \
    WIDEN_HIGH(right, right); \
    ADD(left, left, a); \
    ADD(right, right, b)

void predictLuma(unsigned char *dest, unsigned char *source, int x, int y, int dx, int dy, int average) {
    int halfX = dx & 1, halfY = dy & 1;
    u_long128 b, d, c, a, e, negative, zero;
    int i;
    source += ((y + (dy >> 1)) & 15) * 32;
    source += (x + (dx >> 1)) & 15;
    b = 0; d = 0; c = 0; a = 0; e = 0;
    negative = -1;
    zero = 0;
    if (!halfX) {
        if (!halfY) {
            /* Full-pel copy or bidirectional average; aligned copies unroll four rows. */
            if (average) {
                for (i = 15; i >= 0; i--, source += 32, dest += 16) {
                    if ((int)source & 15) {
                        LOAD_UNALIGNED_QUAD(a, b, source, 0, 8);
                    } else {
                        LOAD_QUAD(a, source, 0);
                    }
                    LOAD_QUAD(b, dest, 0);
                    SUM_PAIR(a, b, c, d);
                    ROUND_AVERAGE(a, b, c, d);
                    PACK(c, b, a);
                    STORE_QUAD(c, dest, 0);
                }
            } else if ((int)source & 15) {
                for (i = 15; i >= 0; i--, source += 32, dest += 16) {
                    LOAD_UNALIGNED_QUAD(a, b, source, 0, 8);
                    STORE_QUAD(a, dest, 0);
                }
            } else {
                for (i = 3; i >= 0; i--, source += 128, dest += 64) {
                    LOAD_QUAD(a, source, 0);
                    LOAD_QUAD(b, source, 32);
                    LOAD_QUAD(c, source, 64);
                    LOAD_QUAD(d, source, 96);
                    STORE_QUAD(a, dest, 0);
                    STORE_QUAD(b, dest, 16);
                    STORE_QUAD(c, dest, 32);
                    STORE_QUAD(d, dest, 48);
                }
            }
        } else {
            /* Vertical half-pel: average adjacent rows (stride 32) with +1 rounding. */
#define LOAD_ROWS() \
    if ((int)source & 15) { \
        LOAD_UNALIGNED_QUAD(a, b, source, 0, 8); \
        LOAD_UNALIGNED_QUAD(b, c, source, 32, 40); \
    } else { \
        LOAD_QUAD(a, source, 0); \
        LOAD_QUAD(b, source, 32); \
    }
#define HALVE_SUM() \
    SUM_PAIR(a, b, c, d); \
    ADD(a, a, rounding); \
    ADD(b, b, rounding); \
    SHIFT_RIGHT(a, a, 1); \
    SHIFT_RIGHT(b, b, 1)
#define ADD_DEST() \
    LOAD_QUAD(c, dest, 0); \
    WIDEN_HIGH(d, c); \
    WIDEN_LOW(c, c); \
    ADD(a, a, c); \
    ADD(b, b, d); \
    ROUND_AVERAGE(a, b, c, d)
            if (average) {
                u_long128 rounding = ROUND_HALF;
                for (i = 15; i >= 0; i--, source += 32, dest += 16) {
                    LOAD_ROWS();
                    HALVE_SUM();
                    ADD_DEST();
                    PACK(c, b, a);
                    STORE_QUAD(c, dest, 0);
                }
            } else {
                u_long128 rounding = ROUND_HALF;
                for (i = 15; i >= 0; i--, source += 32, dest += 16) {
                    LOAD_ROWS();
                    HALVE_SUM();
                    PACK(c, b, a);
                    STORE_QUAD(c, dest, 0);
                }
            }
        }
    } else if (!halfY) {
        /* Horizontal half-pel: average each row with its 1-byte shifted neighbor. */
#define LOAD_COLUMNS() \
    if ((int)source & 15) { \
        LOAD_UNALIGNED_QUAD(a, b, source, 0, 8); \
    } else { \
        LOAD_QUAD(a, source, 0); \
    } \
    LOAD_UNALIGNED_QUAD(b, c, source, 1, 9)
        if (average) {
            u_long128 rounding = ROUND_HALF;
            for (i = 15; i >= 0; i--, source += 32, dest += 16) {
                LOAD_COLUMNS();
                HALVE_SUM();
                ADD_DEST();
                PACK(c, b, a);
                STORE_QUAD(c, dest, 0);
            }
        } else {
            u_long128 rounding = ROUND_HALF;
            for (i = 15; i >= 0; i--, source += 32, dest += 16) {
                LOAD_COLUMNS();
                HALVE_SUM();
                PACK(c, b, a);
                STORE_QUAD(c, dest, 0);
            }
        }
    } else {
        /* Both axes half-pel: average the 2x2 neighborhood with +2 quarter-pel rounding. */
        u_long128 f, g, h;
#define LOAD_SQUARE() \
    if ((int)source & 15) { \
        LOAD_UNALIGNED_QUAD(a, b, source, 0, 8); \
        LOAD_UNALIGNED(b, source, 32); \
        LOAD_UNALIGNED(c, source, 40); \
        JOIN(c, c, b); \
    } else { \
        LOAD_QUAD(a, source, 0); \
        LOAD_QUAD(c, source, 32); \
    } \
    LOAD_UNALIGNED_QUAD(b, d, source, 1, 9); \
    LOAD_UNALIGNED_QUAD(d, e, source, 33, 41)
#define QUARTER_SUM() \
    WIDEN_LOW(e, a); \
    WIDEN_HIGH(f, a); \
    WIDEN_LOW(g, b); \
    WIDEN_HIGH(h, b); \
    WIDEN_LOW(a, c); \
    WIDEN_HIGH(b, c); \
    WIDEN_LOW(c, d); \
    WIDEN_HIGH(d, d); \
    ADD(a, a, c); \
    ADD(e, e, g); \
    ADD(a, a, e); \
    ADD(b, b, d); \
    ADD(f, f, h); \
    ADD(b, b, f); \
    ADD(a, a, rounding); \
    ADD(b, b, rounding); \
    SHIFT_RIGHT(a, a, 2); \
    SHIFT_RIGHT(b, b, 2)
        if (average) {
            u_long128 rounding = ROUND_QUARTER;
            for (i = 15; i >= 0; i--, source += 32, dest += 16) {
                LOAD_SQUARE();
                QUARTER_SUM();
                ADD_DEST();
                PACK(c, b, a);
                STORE_QUAD(c, dest, 0);
            }
        } else {
            u_long128 rounding = ROUND_QUARTER;
            for (i = 15; i >= 0; i--, source += 32, dest += 16) {
                LOAD_SQUARE();
                QUARTER_SUM();
                PACK(c, b, a);
                STORE_QUAD(c, dest, 0);
            }
        }
    }
}

#undef LOAD_ROWS
#undef LOAD_COLUMNS
#undef LOAD_SQUARE
#undef HALVE_SUM
#undef ADD_DEST
#undef QUARTER_SUM

/* Chroma rows are eight samples wide; two rows share a quadword unless the
 * horizontal filter needs each row's ninth sample. One aligned row loads
 * directly into the low half of a 128-bit register via ld. */
static __inline__ u_long128 loadRow(unsigned char *row) {
    u_long128 samples;
    __asm__ volatile("ld %0,%1" : "=r"(samples) : "m"(*(u_long *)row));
    return samples;
}
#define STORE_ROW(base, row) EE_STORE_PPACB_ROW(base, row, zero)
#define LOAD_WIDE_ROW(out, base) EE_LOAD_PEXTLB_ROW(out, base, zero)
#define LOAD_UNALIGNED_PAIR(out, scratch, base, low, high) \
    EE_LOAD_UNALIGNED_PAIR(out, scratch, base, low, high)
#define LOAD_PAIR(out, scratch, base, low, high) EE_LOAD_PAIR(out, scratch, base, low, high)
#define LOAD_TWICE(out, base, offset) EE_LOAD_DUP_LD(out, base, offset)
#define LOAD_ROW_PAIR() \
    if ((int)source & 15) { \
        LOAD_UNALIGNED_QUAD(a, b, source, 0, 16); \
    } else { \
        LOAD_PAIR(a, b, source, 0, 16); \
    }
#define LOAD_ROWS() \
    if ((int)source & 15) { \
        LOAD_UNALIGNED_QUAD(a, b, source, 0, 32); \
        LOAD_UNALIGNED(b, source, 16); \
        JOIN(b, b, b); \
    } else { \
        LOAD_PAIR(a, b, source, 0, 32); \
        LOAD_TWICE(b, source, 16); \
    }
#define HALVE_SUM() \
    SUM_PAIR(a, b, c, d); \
    ADD(a, a, rounding); \
    ADD(b, b, rounding); \
    SHIFT_RIGHT(a, a, 1); \
    SHIFT_RIGHT(b, b, 1)
#define ADD_DEST() \
    LOAD_QUAD(d, dest, 0); \
    WIDEN_LOW(c, d); \
    WIDEN_HIGH(d, d); \
    ADD(a, a, c); \
    ADD(b, b, d); \
    ROUND_AVERAGE(a, b, c, d)
#define LOAD_COLUMNS() \
    if ((int)source & 15) { \
        LOAD_UNALIGNED(a, source, 0); \
    } else { \
        a = loadRow(source); \
    } \
    LOAD_UNALIGNED(b, source, 1); \
    WIDEN_LOW(a, a); \
    WIDEN_LOW(b, b); \
    ADD(a, a, b); \
    ADD(a, a, rounding); \
    SHIFT_RIGHT(a, a, 1)
#define LOAD_SQUARE() \
    if ((int)source & 15) { \
        LOAD_UNALIGNED(a, source, 0); \
        LOAD_UNALIGNED(c, source, 16); \
    } else { \
        a = loadRow(source); \
        c = loadRow(source + 16); \
    } \
    LOAD_UNALIGNED(b, source, 1); \
    LOAD_UNALIGNED(d, source, 17); \
    WIDEN_LOW(a, a); \
    WIDEN_LOW(b, b); \
    WIDEN_LOW(c, c); \
    WIDEN_LOW(d, d); \
    ADD(a, a, b); \
    ADD(c, c, d); \
    ADD(a, a, c); \
    ADD(a, a, rounding); \
    SHIFT_RIGHT(a, a, 2)
#define ADD_DEST_ROW() \
    LOAD_WIDE_ROW(b, dest); \
    ADD(a, a, b); \
    GREATER(c, a, negative); \
    SHIFT_RIGHT(c, c, 15); \
    ADD(a, a, c); \
    SHIFT_RIGHT(a, a, 1)

void predictChroma(unsigned char *dest, unsigned char *source, int x, int y, int dx, int dy, int average) {
    int halfX = dx & 1, halfY = dy & 1;
    u_long128 a, d, c, b, negative, zero;
    int i;
    source += ((y + (dy >> 1)) & 7) * 16;
    source += (x + (dx >> 1)) & 7;
    a = 0; d = 0; c = 0; b = 0;
    negative = -1;
    zero = 0;
    if (!halfX) {
        if (!halfY) {
            if (average) {
                for (i = 3; i >= 0; i--, source += 32, dest += 16) {
                    LOAD_ROW_PAIR();
                    LOAD_QUAD(b, dest, 0);
                    SUM_PAIR(a, b, c, d);
                    ROUND_AVERAGE(a, b, c, d);
                    PACK(c, b, a);
                    STORE_QUAD(c, dest, 0);
                }
            } else {
                for (i = 3; i >= 0; i--, source += 32, dest += 16) {
                    LOAD_ROW_PAIR();
                    STORE_QUAD(a, dest, 0);
                }
            }
        } else {
            u_long128 rounding = ROUND_HALF;
            if (average) {
                for (i = 3; i >= 0; i--, source += 32, dest += 16) {
                    LOAD_ROWS();
                    HALVE_SUM();
                    ADD_DEST();
                    PACK(c, b, a);
                    STORE_QUAD(c, dest, 0);
                }
            } else {
                for (i = 3; i >= 0; i--, source += 32, dest += 16) {
                    LOAD_ROWS();
                    HALVE_SUM();
                    PACK(c, b, a);
                    STORE_QUAD(c, dest, 0);
                }
            }
        }
    } else if (!halfY) {
        u_long128 rounding = ROUND_HALF;
        if (average) {
            for (i = 7; i >= 0; i--, source += 16, dest += 8) {
                LOAD_COLUMNS();
                ADD_DEST_ROW();
                STORE_ROW(dest, a);
            }
        } else {
            for (i = 7; i >= 0; i--, source += 16, dest += 8) {
                LOAD_COLUMNS();
                STORE_ROW(dest, a);
            }
        }
    } else {
        u_long128 rounding = ROUND_QUARTER;
        if (average) {
            for (i = 7; i >= 0; i--, source += 16, dest += 8) {
                LOAD_SQUARE();
                ADD_DEST_ROW();
                STORE_ROW(dest, a);
            }
        } else {
            for (i = 7; i >= 0; i--, source += 16, dest += 8) {
                LOAD_SQUARE();
                STORE_ROW(dest, a);
            }
        }
    }
}
