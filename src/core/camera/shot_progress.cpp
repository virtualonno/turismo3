#include "core/camera/shot_transition.h"
#include "core/camera/shot_car.h"
#include "core/camera/shot_state.h"
#include "core/camera/shot_bank.h"
#include "core/race/race_course.h"
#include "core/system/video_mode.h"
#include <new>
#include "core/system/unit_arena_64.h"

struct BlendState {
    float values[5];
    int enabled;
};

struct ShotPosition {
    float x, y, z, distance, progress;
    int lap;
};

struct ShotPairRace {
    char pad00[24];
    void *grid;
};

struct ShotPairState {
    short flags, phase;
    ShotPairRace *race;
    short first, second;
    char pad0c[10];
    short mode;
    void *targets[2];
    char pad20[208 - 32];
    short remaining;

    ShotGrid *grid() const { return static_cast<ShotGrid *>(race->grid); }
};

struct ShotSession {
    char pad00[56];
    RaceCourse *course;
};

struct ShotFrame {
    char header[4];
    ShotSession *race;
    char pad08[14];
    short mode;
    CameraTarget *targets[2];
    char pad20[20];
    short changed, elapsed;
    float distance, progress, position[3];
    float heading, pitch, roll, weight;
    float previousDistance, previousProgress, previous[3];
    int lap;
    char pad74[44];
    int previousMode;
    CameraTarget *previousTargets[2];
    char padac[20];
    ShotCurve curve;
    short remaining, duration;
};

void resetShotState(ShotState *view, ShotRace *race, int index) {
    view->flags = 0;
    view->phase = 0;
    view->first = index;
    view->mode = 0;
    view->targets[0] = 0;
    if (race) view->targets[0] = race->grid->cars[index];
    view->race = race;
    view->savedIndex = index;
    view->lap = 1;
    view->tracking = 0;
    view->changed = 0;
    view->elapsed = 0;
    view->distance = view->progress = 0.0f;
    view->position[0] = view->position[1] = view->position[2] = 0.0f;
    view->previous[0] = view->previous[1] = view->previous[2] = 0.0f;
    view->scale = 1.0f;
    view->previousMode = -1;
    view->remaining = 0;
    view->curve.configure(0.0f, 0.0f, 3.0f);
}

void resetBlend(BlendState *p) {
    p->values[0] = p->values[1] = p->values[2] = p->values[3] = p->values[4] = 0.0f;
    p->enabled = 1;
}

void trackShotCar(MapCar *car, RaceCourse *course, ShotPosition *point) {
    int lap = car->lap;
    if (lap > 0) lap = (lap - 1) % course->cameraSpan() + 1;
    else lap = 0;
    point->x = car->positionX(0.0f);
    point->y = car->positionY(0.0f);
    point->z = car->positionZ(0.0f);
    point->distance = course->length() * lap + car->progress(0.0f);
    point->progress = car->progress(0.0f);
    point->lap = lap;
}

void trackShotPair(MapCar *car, MapCar *other, RaceCourse *course, ShotPosition *point) {
    int lap = car->lap;
    if (lap > 0) lap = (lap - 1) % course->cameraSpan() + 1;
    else lap = 0;
    point->distance = course->length() * lap + car->progress(0.0f);
    point->progress = car->progress(0.0f);
    point->x = (car->positionX(0.0f) + other->positionX(0.0f)) * 0.5f;
    point->y = (car->positionY(0.0f) + other->positionY(0.0f)) * 0.5f;
    point->z = (car->positionZ(0.0f) + other->positionZ(0.0f)) * 0.5f;
    point->lap = lap;
}

extern "C" void evaluateShot(ShotFrame *view, int step) {
    ShotPosition point, from, old;
    RaceCourse *course = view->race->course;
    float weight = 0.0f, roll = 0.0f, pitch = 0.0f, heading = 0.0f;
    float amount = 1.0f;
    resetBlend((BlendState *)&point);
    resetBlend((BlendState *)&from);
    if (step) {
        view->changed = 0;
        if (view->remaining > 0 && --view->remaining == 0) view->elapsed = 0;
    }
    switch (view->mode) {
    case 0: {
        MapCar *car = view->targets[0]->car;
        heading = car->heading(0.0f);
        pitch = car->pitch(0.0f);
        roll = car->roll(0.0f);
        trackShotCar(car, course, &point);
        break;
    }
    case 1:
        trackShotPair(view->targets[0]->car, view->targets[1]->car, course, &point);
        break;
    }
    from = point;
    if (view->remaining > 0) {
        switch (view->previousMode) {
        case 0:
            trackShotCar(view->previousTargets[0]->car, course, &old);
            break;
        case 1:
            trackShotPair(view->previousTargets[0]->car, view->previousTargets[1]->car, course, &old);
            break;
        }
        float ratio = view->curve.evaluate((float)view->remaining / view->duration);
        amount = 1.0f - ratio;
        point.x = point.x * amount + old.x * ratio;
        point.y = point.y * amount + old.y * ratio;
        point.z = point.z * amount + old.z * ratio;
    }
    switch (view->mode) {
    case 0:
        weight = 1.0f;
        if (view->previousMode == 1) weight = amount;
        break;
    case 1:
        weight = 0.0f;
        if (view->previousMode == 0) weight = 1.0f - amount;
        break;
    }
    view->position[0] = point.x;
    view->position[1] = point.y;
    view->position[2] = point.z;
    view->heading = heading;
    view->pitch = pitch;
    view->roll = roll;
    view->weight = weight;
    view->distance = point.distance;
    view->progress = point.progress;
    view->lap = point.lap;
    view->previous[0] = from.x;
    view->previous[1] = from.y;
    view->previous[2] = from.z;
    view->previousDistance = from.distance;
    view->previousProgress = from.progress;
}

void ShotTransition::save() {
    saved = 1;
    for (int i = 0; i < 7; ++i)
        savedParameters[i] = parameters[i];
    savedMode = mode;
    savedX = x;
    savedY = y;
    savedZ = z;
}

extern "C" void resetShotTime(ShotTransition *shot) {
    shot->remaining = 0;
    evaluateShot(reinterpret_cast<ShotFrame *>(shot), 0);
}

void beginShotTransition(ShotState *view, int car, int frames) {
    view->elapsed = 0;
    if (view->tracking == 1 && view->first != car) {
        view->changed = 1;
        view->tracking = 0;
    }
    switch (view->mode) {
    case 0:
        view->previousMode = 0;
        view->previousTargets[0] = view->targets[0];
        break;
    case 1:
        view->previousMode = 1;
        view->previousTargets[0] = view->targets[0];
        view->previousTargets[1] = view->targets[1];
        break;
    }
    const int limit = VideoFrameRate;
    if (frames > limit) frames = limit;
    view->remaining = frames;
    if (frames < 0) frames = 1;
    view->duration = frames;
}

int initializeShotView(void *data, int car, int frames) {
    ShotState *view = (ShotState *)data;
    int active = view->remaining > 0;
    beginShotTransition(view, car, frames);
    view->mode = 0;
    view->first = car;
    view->targets[0] = view->race->grid->cars[car];
    return active;
}

int initializeDualShot(ShotPairState *view, int first, int second, int frames) {
    int count = view->grid()->count;
    int active = view->remaining > 0;
    beginShotTransition((ShotState *)view, first, frames);
    if (first >= count || second >= count) {
        initializeShotView(view, 0, frames);
        return active;
    }
    view->mode = 1;
    view->first = first;
    view->second = second;
    view->targets[0] = view->grid()->cars[first];
    view->targets[1] = view->grid()->cars[second];
    return active;
}

extern "C" void refreshShot(ShotTransition *shot) {
    evaluateShot(reinterpret_cast<ShotFrame *>(shot), 0);
}

float ShotTransition::progress() {
    float result = 1.0f;
    if (mode == 0 && remaining > 0)
        result -= (float)remaining / duration;
    return result;
}

int ShotTransition::targetIndex() {
    int index = -1;
    if (mode == 1)
        index = parameters[1];
    return index;
}

int ShotTransition::savedPosition(float *outX, float *outY, float *outZ) {
    if (saved != 1)
        return 0;
    *outX = savedX;
    *outY = savedY;
    *outZ = savedZ;
    return 1;
}

extern "C" {
void shotTargetPosition(ShotState *shot, int index, float *x, float *y, float *z) {
    MapCar *car = shot->targets[index]->car;
    *x = car->positionX(0.0f);
    *y = car->positionY(0.0f);
    *z = car->positionZ(0.0f);
}

int shotIncludesCar(ShotState *shot, int car) {
    int match = 0;
    switch (shot->mode) {
    case 0:
        match = car == shot->first;
        break;
    case 1:
        if (car == shot->first) match = 1;
        if (car == shot->second) match = 1;
        break;
    }
    return match;
}
}
