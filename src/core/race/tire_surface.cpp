#include "core/race/car_physics.h"

float wheelSpeedForce(CarPhysics *car, int wheel, float *scale);

static inline void scaleContact(WheelState *contact, float x, float y, float *outX, float *outY) {
    *outX = x * contact->surfaceScaleX;
    *outY = y * contact->surfaceScaleY;
}

void CarPhysics::scaleSurface0Or7To9(int wheel, float x, float y, float *outX, float *outY) {
    CarStateSub *s = &state;
    WheelState *contact = &s->wheels[wheel];
    switch (contact->surface) {
    case 0:
    case 7:
    case 8:
    case 9:
        scaleContact(contact, x, y, outX, outY);
        break;
    }
}

void scaleWheelSpeedForce(CarPhysics *car, int wheel, float x, float y, float *outX, float *outY) {
    switch (car->state.wheels[wheel].surface) {
    case 0:
    case 7:
    case 8:
    case 9:
        float scale;
        float force = wheelSpeedForce(car, wheel, &scale);
        *outX = x * force;
        *outY = y * scale;
        break;
    }
}

void CarPhysics::scaleSurface6Or12Or14(int wheel, float x, float y, float *outX, float *outY) {
    CarStateSub *s = &state;
    WheelState *contact = &s->wheels[wheel];
    switch (contact->surface) {
    case 6:
    case 12:
    case 14:
        scaleContact(contact, x, y, outX, outY);
        break;
    }
}

void CarPhysics::scaleSurface5(int wheel, float x, float y, float *outX, float *outY) {
    CarStateSub *s = &state;
    WheelState *contact = &s->wheels[wheel];
    if (contact->surface == 5)
        scaleContact(contact, x, y, outX, outY);
}

extern "C" void raceUnitHook(void) {
}

void CarPhysics::scaleSurface1Or13(int wheel, float x, float y, float *outX, float *outY) {
    CarStateSub *s = &state;
    WheelState *contact = &s->wheels[wheel];
    switch (contact->surface) {
    case 1:
    case 13:
        scaleContact(contact, x, y, outX, outY);
        break;
    }
}

void CarPhysics::scaleSurface2To4(int wheel, float x, float y, float *outX, float *outY) {
    CarStateSub *s = &state;
    WheelState *contact = &s->wheels[wheel];
    switch (contact->surface) {
    case 2:
    case 3:
    case 4:
        scaleContact(contact, x, y, outX, outY);
        break;
    }
}
