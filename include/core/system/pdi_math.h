#ifndef CORE_SYSTEM_PDI_MATH_H
#define CORE_SYSTEM_PDI_MATH_H

/* Single-precision angles in radians. */
float raceSine(float angle);
float raceCosine(float angle);
float sceneAtan2(float y, float x);
extern "C" void sinCosPair(float angle, float *sine, float *cosine);

#endif
