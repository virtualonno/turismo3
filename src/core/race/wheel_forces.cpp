#include "core/race/car_physics.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/wheel_force_settings.h"
#include <new>

extern SpeedForceTable speedForceCurves;

void initSpeedForces(const WheelForceSettings *settings) {
    const SpeedForceSettings *s = &settings->speed;
    SpeedForceTable *table = &speedForceCurves;
    float gain = s->frontGain / 10.0f / 100.0f;
    float scale = s->axleScale / 10.0f;
    table->axle[0].coefficient = scale * gain * gain;
    table->axle[0].lowSpeed = s->frontLow * 2.777778f;
    table->axle[0].highSpeed = s->frontHigh * 2.777778f;
    table->axle[0].lowValue = s->frontStart * 100;
    table->axle[0].highValue = s->frontEnd * 100;
    table->axle[0].maximum = s->frontMax / 10.0f;
    gain = s->rearGain / 10.0f / 100.0f;
    table->axle[1].coefficient = scale * gain * gain;
    table->axle[1].lowSpeed = s->rearLow * 2.777778f;
    table->axle[1].highSpeed = s->rearHigh * 2.777778f;
    table->axle[1].lowValue = s->rearStart / 100.0f;
    table->axle[1].highValue = s->rearEnd / 100.0f;
    table->axle[1].maximum = s->rearMax / 10.0f;

    table->narrow = s->narrow / 100.0f;
    table->wide = s->wide / 100.0f;
    table->wheel.coefficient = s->wheelCoefficient / 100.0f;
    table->wheel.lowSpeed = s->wheelLow * 2.777778f;
    table->wheel.highSpeed = s->wheelHigh * 2.777778f;
    table->wheel.lowValue = s->wheelStart / 100.0f;
    table->wheel.highValue = s->wheelEnd / 100.0f;
    table->wheel.maximum = s->wheelMax / 10.0f;

    table->driveLow = s->driveLow / 100.0f;
    table->driveHigh = s->driveHigh / 100.0f;
    table->driveLimit = s->driveLimit * 9.8f;
    float base = s->speedBase / 10.0f;
    float maximum = s->speedMaximum / 10.0f;
    table->speedBase = base;
    table->speedGain = (maximum - base) / 1047.1976f;
    table->motionGain = s->motionGain / 100.0f;
    table->levelGain = s->levelGain / 100.0f;
    table->levelDecay = s->levelDecay / 100.0f;
    table->motionDecay = s->motionDecay / 10.0f;
    table->response = s->response / 100.0f;
}

static inline float sampleRearForce(const SpeedForceCurve *curves, float speed) {
    if (speed < 0.0f) speed = -speed;
    float value;
    if (speed < curves[1].lowSpeed) value = curves[1].lowValue;
    else if (speed > curves[1].highSpeed) value = curves[1].highValue;
    else value = curves[1].lowValue + (speed - curves[1].lowSpeed) *
                 (curves[1].highValue - curves[1].lowValue) / (curves[1].highSpeed - curves[1].lowSpeed);
    return value;
}

float driveSpeed(CarPhysics *car);

SpeedForceTable speedForceCurves __attribute__((section(".bss"), aligned(8))) = { { { 0.0f } } };

float frontSpeedForce(CarPhysics *car, short *out) {
    CarStateSub *state = &car->state;
    SpeedForceCurve *curve = speedForceCurves.axle;
    float scale = car->params.speedForceScale;
    float speed = state->vx;
    float force = curve->coefficient * scale * speed * speed;
    force *= 1.0f - state->draftLevel;
    *out = (short)curve->sample(speed);
    if (force > curve->maximum) force = curve->maximum;
    return force;
}

float rearSpeedForce(CarPhysics *car, float *out) {
    CarStateSub *state = &car->state;
    SpeedForceCurve *curves = speedForceCurves.axle;
    float scale = car->params.speedForceScale;
    float speed = state->vx;
    float force = curves[1].coefficient * scale * speed * speed;
    force *= 1.0f - state->draftLevel;
    *out = sampleRearForce(curves, speed);
    if (force > curves[1].maximum) force = curves[1].maximum;
    return force;
}

float wheelSpeedForce(CarPhysics *car, int wheel, float *scale) {
    CarParamsSub *params = &car->params;
    CarStateSub *state = &car->state;
    WheelState *contact = &state->wheels[wheel];
    SpeedForceTable *table = &speedForceCurves;
    int active = 1;
    if (contact->speedForceEnabled) {
        switch (contact->surface) {
        case 0:
        case 1:
        case 7:
        case 8:
        case 9:
            break;
        default:
            active = 0;
        }
    } else {
        active = 0;
    }
    if (!active) {
        *scale = table->wheel.lowValue;
        return 0.0f;
    }

    const float narrow = 0.135f;
    const float wide = 0.35500002f;
    float factor = params->transmission.tireWidth[wheel >> 1];
    if (factor < narrow) factor = table->narrow;
    else if (factor > wide) factor = table->wide;
    else factor = table->narrow + (factor - narrow) * (table->wide - table->narrow) / (wide - narrow);

    float speed = contact->rollingSpeed;
    if (speed < 0.0f) speed = -speed;
    float force = speed / 100.0f;
    force = force * force * table->wheel.coefficient * factor;
    float value;
    if (speed < table->wheel.lowSpeed) value = table->wheel.lowValue;
    else if (speed > table->wheel.highSpeed) value = table->wheel.highValue;
    else value = table->wheel.lowValue + (speed - table->wheel.lowSpeed) *
                 (table->wheel.highValue - table->wheel.lowValue) / (table->wheel.highSpeed - table->wheel.lowSpeed);
    *scale = value;
    if (force > table->wheel.maximum) force = table->wheel.maximum;
    return force;
}

float gearSpeedForce(CarPhysics *car, float *scale) {
    CarStateSub *state = &car->state;
    SpeedForceTable *table = &speedForceCurves;
    if (!car->gearbox.fitted || !state->clutchState) {
        *scale = 1.0f;
        return 0.0f;
    }
    float force = state->absDriveTorque;
    float limit = table->driveLimit;
    if (force < 0.0f) force = -force;
    if (force > limit) force = limit;
    force = force * car->params.transmission.gearRatios[state->f_436] /
            (limit * car->params.transmission.gearRatios[1]);
    force = table->driveLow + (table->driveHigh - table->driveLow) * force;
    float speed = driveSpeed(car);
    if (speed < 0.0f) speed = -speed;
    *scale = table->speedBase + speed * table->speedGain;
    return force;
}

void updateChassisMotion(CarPhysics *car) {
    CarStateSub *state = &car->state;
    SpeedForceTable *table = &speedForceCurves;
    float input = state->turboThrottle;
    if (input > 1.0f) input = 1.0f;
    int level = (int)((input * 3.0f + 1.0f) * 32.0f * table->levelGain);
    if (level > 127) level = 127;
    input -= 0.375f;
    if (input < 0.0f) input = -input;
    input += 0.375f;
    float gain = 1.0f;
    if (state->clutchState != 1) gain = 0.5f;
    int motion = (int)(input * gain * 127.0f * table->motionGain);
    if (motion > 127) motion = 127;
    state->engineLoadLevel = (state->engineLoadLevel + level) / 2;
    state->chassisMotionLevel = (state->chassisMotionLevel + motion) / 2;
    int decay = (int)(state->turboWhineLevel * table->levelDecay);
    if (decay > 127) decay = 127;
    state->turboWhineLevel = decay;
    state->blowoffLevel *= table->motionDecay;
}

void clearCarContactVibration(unsigned int car) {
    ((CarPhysics *)car)->contactVibration = 0.0f;
}

extern "C" void setContactVibration(CarPhysics *car, float strength, int type, int edge) {
    if (type == -1) return;
    float level = 0.0f;
    switch (type) {
    case 0:
        level = strength / 50000.0f;
        break;
    case 1:
        level = strength * 2.0f;
        break;
    case 2:
        level = strength / 50.0f;
        if (level < 0.0f) level = -level;
        break;
    }
    if (level > 1.0f) level = 1.0f;
    if (level < 0.2f) level = 0.0f;
    if (car->contactVibration < level) {
        car->contactVibration = level;
        car->contactType = type;
        car->contactEdge = edge;
    }
}

float readCarSpeed(CarPhysics *car, float *scale, int *gear, int *direction) {
    if (scale) *scale = 1.0f;
    if (gear) *gear = car->contactType;
    if (direction) *direction = car->contactEdge;
    return car->contactVibration * speedForceCurves.response;
}

void notifyCarContact(CarPhysics *car, int type, int edge, float strength) {
    car->conductor->v41(car, type, edge, strength);
    setContactVibration(car, strength, type, edge);
}
