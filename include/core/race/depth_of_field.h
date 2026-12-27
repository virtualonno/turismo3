#ifndef CORE_RACE_DEPTH_OF_FIELD_H
#define CORE_RACE_DEPTH_OF_FIELD_H

#include "core/graphics/surface.h"

struct DepthOfField {
    float focalLength;
    float focalScale;
    float fNumber;
    float sensorWidth;
    float focusDistance;
    float nearPlane;
    float farPlane;
    float maxFrontBlur;
    float maxBackBlur;
    int frontSteps;
    int backSteps;
    Surface workSurface;

    DepthOfField();
    void updateProjection();
};

#endif
