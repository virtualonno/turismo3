#include "core/ai/course_line.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/r5900_math.h"
#include "core/race/driver_line.h"
#include <new>
#include "core/system/unit_arena_64.h"

int driverLineRunPointCount(unsigned, unsigned);
RunPoint *driverLineRunPoints(unsigned, unsigned);
float raceCosine(float);

static inline int tireWearActive(DynamicsConductor *race) {
    int active = 1;
    if (race->freshTire.maxWear == 0.0f) active = 0;
    return active;
}

static inline float cornerRoot(LineTuning *tuning, float force) {
    float factor = 1.0f, root;
    for (int i = 2; i >= 0; --i) {
        root = eeSqrtf(force * factor);
        factor = tuning->downforce * root * root + 1.0f;
    }
    return root;
}

static inline float withOffsets(LineTuning *tuning, float root, int adjust, int offset) {
    return tuning->speed * root + (tuning->speedBias + adjust * 10 * 0.2777778f + offset * 0.2777778f);
}

float driverCurveSpeed(DriverLine *line, int index) {
    CarPhysics *car = line->car;
    CarParamsSub *params = &car->params;
    CarStateSub *state = &car->state;
    RunPoint *points = driverLineRunPoints((unsigned)line, line->index);
    float front = line->tuning.frontGripBias;
    int surface = points[index].surface;
    float radius = points[index].radius;
    TireSurfaceParams *frontTire = params->tireSurface(0, surface);
    TireSurfaceParams *rearTire = params->tireSurface(2, surface);
    float grip[2];
    grip[0] = front * frontTire->surfaceGrip[surface] * frontTire->loadGrip;
    grip[1] = (1.0f - front) * rearTire->surfaceGrip[surface] * rearTire->loadGrip;
    float total;
    if (tireWearActive(line->conductor) && !(state->pitFlags & 0x10)) {
        total = 0.0f;
        for (int i = 0; i < 4; ++i)
            total += state->wheels[i].wearGripFactor * grip[i >> 1] * 0.5f;
    } else {
        total = grip[0] + grip[1];
    }
    if (radius >= 0.0f) {
        total *= radius;
        if (points[index].dirZ < 0.0f) total /= raceCosine(points[index].dirZ) + 1.0f;
    } else {
        total *= -radius;
        if (points[index].dirZ > 0.0f) total /= 1.0f - raceCosine(points[index].dirZ);
    }
    float root = cornerRoot(&line->tuning, total);
    float speed = withOffsets(&line->tuning, root, line->lineAdjustment, (signed char)points[index].adjustments[1]);
    if (speed > params->topSpeed) speed = params->topSpeed;
    else if (speed < 5.555556f) speed = 5.555556f;
    return speed;
}

void advanceDriverLine(DriverLine *line) {
    CarParamsSub *params = &line->car->params;
    int count = driverLineRunPointCount((unsigned)line, line->index);
    RunPoint *points = driverLineRunPoints((unsigned)line, line->index);
    line->previousType = line->type;
    line->previousSpeed = line->speed;
    if (line->point != count)
        line->type = points[line->point].type;
    else
        line->type = points[count - 1].type;
    switch (line->type) {
    case 0:
        line->speed = params->topSpeed;
        break;
    case 1:
    case 2:
        line->speed = driverCurveSpeed(line, line->point != count ? line->point : count - 1);
        break;
    }
}

extern "C" void refreshDriverLine(DriverLine *line) {
    CarParamsSub *params = &line->car->params;
    CarStateSub *state = &line->car->state;
    int count = driverLineRunPointCount((unsigned)line, line->index);
    RunPoint *points = driverLineRunPoints((unsigned)line, line->index);
    float distance = state->progress;
    line->point = count;
    for (int i = 0; i < count; ++i) {
        if (distance < points[i].dist) {
            line->point = i;
            break;
        }
    }
    int previous = line->point + count - 1;
    while (previous >= count) previous -= count;
    line->type = points[previous].type;
    if (!line->type) line->speed = params->topSpeed;
    else line->speed = driverCurveSpeed(line, previous);
    advanceDriverLine(line);
}
