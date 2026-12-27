#include "core/race/car_physics.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/frame_samples.h"

struct TireWearParams {
    float loadScale;
    float coolRate;
    float speedOffset;
    float wearFloor;
};

extern TireWearParams tireWearParams;

TireWearParams tireWearParams __attribute__((section(".bss"), aligned(16))) = { 0.0f, 0.0f, 0.0f, 0.0f };

extern "C" void initRaceLimitsTable() {
    CarSetupOptions *options = &defaultCarOptions;
    TireWearParams *p = &tireWearParams;
    int value = options->tireLoadRaw;
    if (!value) value = 1;
    p->loadScale = 1.0f / (value * 9800.0f);
    value = options->tireCoolingRaw;
    if (!value) value = 1;
    p->coolRate = 1.0f / (value * 0.1f * 100.0f);
    p->speedOffset = options->tireSpeedOffsetKmh * (1.0f / 3.6f);
    p->wearFloor = options->tireWearFloorPercent * 0.01f;
}

void updateTireWear(CarPhysics *car) {
    float dt = car->distanceScale;
    CarParamsSub *params = &car->params;
    TireWearParams *p = &tireWearParams;
    for (int i = 0; i < 4; ++i) {
        WheelState *wheel = &car->state.wheels[i];
        int axle = i >> 1;
        float speed = wheel->rollingSpeed;
        float load = params->brakeTorque[axle] * params->transmission.tireRadius[axle];
        if (speed < 0.0f) {
            speed = -speed;
        }
        float w = wheel->wheelRotation;
        float wear = load * wheel->brakeLevel * speed * p->loadScale;
        float cool = (speed + p->speedOffset) * p->coolRate * (w + p->wearFloor);
        w += (wear - cool) * dt;
        if (w > 1.0f) {
            w = 1.0f;
        } else if (w < 0.0f) {
            w = 0.0f;
        }
        wheel->wheelRotation = w;
    }
}

float squaredWheelRotation(const WheelSamples *car, int wheel, float t) {
    float next = car->nextRotation[wheel];
    float start = car->state.wheels[wheel].wheelRotation;
    float value = (next - start) * t + start;
    return value * value;
}
