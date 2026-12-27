#include "gt3/compiler.h"
#include "core/race/car_physics.h"
#include "core/race/wheel_contacts.h"
#include "core/system/unit_arena_64.h"
#include <new>

float tractionAdjustment(float param_0, float param_1, float param_2) {
    float val_1, val_2;

    if (param_0 < 0.0f) {
        param_0 = -param_0;
    }
    val_1 = param_0 - param_2;
    if (val_1 < 0.0f) {
        return 1.0f;
    }
    val_2 = val_1 * param_1;
    if (1.0f < val_2) {
        return 0.0f;
    }
    return 1.0f - val_2;
}

int tractionEnabled(unsigned int params) {
    return reinterpret_cast<DriveForceParams *>(params)->tractionGain != 0.0f ? 1 : 0;
}

extern "C" void prepareTireForces(CarPhysics *car, DriveForceParams *assist) {
    CarStateSub *state = &car->state;
    TransmissionParams *trans = &car->params.transmission;
    state->tcsAssistState = tractionEnabled(reinterpret_cast<unsigned int>(assist));
    if (!state->tcsAssistState) return;
    float adjustment = tractionAdjustment(state->lateralGripLoad, assist->tractionSlipSlope, assist->tractionSlipThreshold);
    if (state->driveTorque <= 0.0f || state->appliedThrottle == 0.0f) return;
    float minimum = 1.0f, grip = 1.0f, load = 1.0f;
    // Only driven axles contribute to the minimum slip.
    for (int axle = 0; axle < 2; ++axle) {
        switch (trans->centerDiffType) {
        case 0: case 5: case 6:
            if (axle == 0) continue;
            break;
        case 1:
            if (axle == 1) continue;
            break;
        }
        int first = axle * 2;
        for (int side = 0; side < 2; ++side) {
            int i = first + side;
            float slip = state->wheels[i].slipInput;
            if (state->wheels[i].load == 0.0f) continue;
            if (slip < minimum) {
                minimum = slip;
                grip = car->params.tireSurface(i, wheelSurface(&state->wheels[i]))->resistanceY[12];
                load = state->wheels[i].gripLoadScale;
            }
        }
    }
    grip *= adjustment;
    grip *= assist->tractionGripScale;
    float gain = assist->tractionGain * load;
    float scale = (minimum - grip) * gain + 1.0f;
    if (scale < 0.0f) scale = 0.0f;
    else if (scale > 1.0f) scale = 1.0f;
    if (scale < 1.0f) state->tcsAssistState = 2;
    state->appliedThrottle *= scale;
}
