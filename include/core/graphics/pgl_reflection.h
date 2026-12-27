#ifndef CORE_GRAPHICS_PGL_REFLECTION_H
#define CORE_GRAPHICS_PGL_REFLECTION_H

extern "C" {
/* View-space axes that VU1 uses to turn normals into reflection coordinates;
   the last component of each biases or scales a coordinate. */
extern float reflectionAxes[4][4];
/* The scene's axes in world space, then turned toward the reflected direction,
   and the rotation from view to world space. */
extern float sceneAxes[3][4], environmentAxes[3][4], viewRotation[3][4];
/* The eye in world space. */
extern float reflectionOrigin[12];
/* How far the environment texture turns, and its horizontal and vertical extent. */
extern float reflectionShift, reflectionScaleS, reflectionScaleT;

/* Aims the reflection axes along a world direction. */
void setReflectionDirection(float x, float y, float z);
}

#endif
