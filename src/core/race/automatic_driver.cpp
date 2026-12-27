#include "core/race/dynamics_conductor.h"
#include "core/race/car_status.h"

int conductorCountdownFrames(unsigned);
void updateDriverTarget(DriverState *driver);
void updateLaunchTarget(DriverState *driver, int frames);

extern "C" void centerDriverTarget(DriverState *state);

void updateAutomaticDriver(CarPhysics *car, GhostInput *input) {
    CarStateSub *state = &car->state;
    state->handBrakeInput = 0.0f;
    car->state.shiftInput[0] = 0;
    car->state.shiftInput[1] = 0;
    if (state->stationaryHold) {
        updateLaunchTarget((DriverState *)&car->control, conductorCountdownFrames((unsigned)car->conductor));
        car->setLevel(0.0f);
        state->steerAngle = 0.0f;
    } else if (state->pitTimer) {
        updateLaunchTarget((DriverState *)&car->control, state->pitTimer);
        car->setLevel(0.0f);
        state->steerAngle = 0.0f;
    } else if (state->pitState == 8) {
        state->clutchEngagement = 0.0f;
        centerDriverTarget((DriverState *)&car->control);
    } else {
        CarParamsSub *params = &car->params;
        if (!state->clutchState) {
            state->clutchEngagement = 0.0f;
            if (state->engineRpm > params->transmission.shiftRpm * 3 / 4) state->clutchEngagement = 1.0f;
        } else {
            state->clutchEngagement = 1.0f;
            if (state->engineRpm < params->engine.idleRpm) state->clutchEngagement = 0.0f;
        }
        updateDriverTarget((DriverState *)&car->control);
    }
}
