#ifndef CORE_GRAPHICS_EE_MATH_H
#define CORE_GRAPHICS_EE_MATH_H

namespace EeMath {
static inline float sqrt(float x) {
    float result;
    __asm__ volatile("sqrt.s %0, %1" : "=f"(result) : "f"(x));
    return result;
}

static inline float rsqrt(float numerator, float squaredLength) {
    float result;
    __asm__ volatile("rsqrt.s %0, %1, %2" : "=f"(result) : "f"(numerator), "f"(squaredLength));
    return result;
}
}

struct PackedVector3 {
    long xy;
    int z;
} __attribute__((packed));

#endif
