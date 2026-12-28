#ifndef CORE_CAMERA_AUTOMATIC_SHOT_H
#define CORE_CAMERA_AUTOMATIC_SHOT_H

#include "core/camera/shot_car.h"
#include "core/camera/shot_state.h"
#include "core/camera/zoom_projection.h"
#include "core/race/race_course.h"
// These cameras use the early EE kernel EI intrinsic, not the later EIntr call.
#include_next <eekernel.h>

struct AutomaticShot : ZoomProjection {
    unsigned char projectionTail[68];
    float range;
    unsigned char rangeTail[8];
    int elapsed;
    unsigned char elapsedTail[32];
    RaceCourse *course;
    unsigned seed;

    void storeView(const float *position, const float *angle);
    void start(ShotState *view, RaceCourse *course, float duration);
    bool placeAhead(MapCar *car, RaceCourse *course, float duration);
    bool placeBeside(MapCar *car, RaceCourse *course, float duration);
};

extern "C" float automaticCameraYaw(float x, float y, float z);
extern "C" int disableInterrupts();

#endif
