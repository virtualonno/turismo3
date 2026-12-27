#ifndef CORE_RACE_R5900_MATH_H
#define CORE_RACE_R5900_MATH_H

static inline float eeSqrtf(float x) {
    float r;
    __asm__ volatile("sqrt.s %0, %1" : "=f"(r) : "f"(x));
    return r;
}

static inline float eeSqrtfPure(float x) {
    float r;
    __asm__("sqrt.s %0, %1" : "=f"(r) : "f"(x));
    return r;
}

static inline float eeRsqrtf(float num, float den) {
    float r;
    __asm__ volatile("rsqrt.s %0, %1, %2" : "=f"(r) : "f"(num), "f"(den));
    return r;
}

static inline float eeInvSqrtf(float x) {
    float r;
    __asm__ volatile("rsqrt.s %0, %1, %2" : "=f"(r) : "f"(1.0f), "f"(x));
    return r;
}

static inline float eeMinf(float a, float b) {
    float r;
    __asm__("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
}

static inline float eeMaxf(float a, float b) {
    float r;
    __asm__("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
}

#endif
