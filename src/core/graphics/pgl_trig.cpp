#include "ps2_hw.h"
#include "core/graphics/pgl_matrix.h"

int pglPackExponent(float value) {
    float step = 64.0f;
    int fixed = 0, highest = 0;
    int i, fraction, reversed;
    for (i = 10; i >= 0; --i) {
        fixed <<= 1;
        if (value >= step) {
            value -= step;
            fixed |= 1;
            if (highest < i) highest = i;
        }
        step *= 0.5f;
    }
    fraction = fixed & 15;
    fixed >>= 4;
    reversed = 0;
    for (i = 0; i < 4; ++i) {
        reversed <<= 1;
        reversed |= (fraction >> i) & 1;
    }
    fixed |= reversed << 6;
    return fixed | (highest << 16);
}

float pglPowPackedExponent(int exponent, float base) {
    float result = 1.0f;
    float power = base;
    float root = base;
    int highest, i;
    EE_SQRT_S_SELF(root);
    highest = exponent >> 16;
    for (i = highest - 4; i >= 0; --i) {
        if (exponent & 1) result *= power;
        power *= power;
        exponent >>= 1;
    }
    exponent >>= 9 - highest;
    for (i = 4; i >= 0; --i) {
        if (exponent & 1) result *= root;
        exponent >>= 1;
        EE_SQRT_S_SELF(root);
    }
    return result;
}

static inline unsigned long readVector() {
    unsigned long bits;
    VU0_QMFC2_I_VF1(bits);
    return bits;
}

static inline float bitsToFloat(unsigned long bits) {
    float value;
    EE_MTC1_REG(value, bits);
    return value;
}

float pglSinDegrees(float angle) {
    pglSinCosVector(angle);
    return bitsToFloat(readVector());
}

float pglCosDegrees(float angle) {
    pglSinCosVector(angle);
    return bitsToFloat(readVector() >> 32);
}

/* Moves the low word into a float register and brings the next one down. */
#define TAKE_FLOAT(target, bits) do { \
        target = bitsToFloat(bits); \
        bits >>= 32; \
    } while (0)

void sinCosDeg(float *sine, float *cosine, float angle) {
    pglSinCosVector(angle);
    unsigned long bits = readVector();
    float first, second;
    TAKE_FLOAT(first, bits);
    second = bitsToFloat(bits);
    *sine = first;
    *cosine = second;
}

float atan2Eighths(float param_0, float param_1) {
    float val_1 = -param_0;
    if (param_0 < param_1) {
        if (val_1 < param_1) {
            return param_0 / param_1;
        }
        return 6.0f - param_1 / param_0;
    }
    if (val_1 < param_1) {
        return 2.0f - param_1 / param_0;
    }
    return param_0 / param_1 + 4.0f;
}
