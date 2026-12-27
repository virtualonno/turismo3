#ifndef CORE_GRAPHICS_FLOAT_LIMITS_H
#define CORE_GRAPHICS_FLOAT_LIMITS_H

/* The volatile forms keep each clamp's comparisons in source order. */
static inline float maximum(float a, float b) {
    float result;
    __asm__ volatile("max.s %0, %1, %2" : "=f"(result) : "f"(a), "f"(b));
    return result;
}
static inline float minimum(float a, float b) {
    float result;
    __asm__ volatile("min.s %0, %1, %2" : "=f"(result) : "f"(a), "f"(b));
    return result;
}
static inline float clamp(float value, float low, float high) {
    return minimum(maximum(value, low), high);
}

#endif
