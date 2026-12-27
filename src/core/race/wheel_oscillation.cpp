#include "core/race/car_physics.h"
#include "core/system/vu0_random.h"

float wheelBaseGain = 5.0f;
float wheelSpeedGain = 5.0f;
float wheelSpeedChance = 0.02f;
float wheelSurfaceGain = 20.0f;
float wheelSurfaceChance = 0.04f;
float wheelRestore = 100.0f;
static float wheelDamping = 5.0f;

void updateWheelOscillation(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    for (int i = 0; i < 4; ++i) {
        WheelState *wheel = &state->wheels[i];
        float value = wheel->wearScale;
        float velocity = wheel->oscillationVelocity;
        float force = car->state.longitudinalAccel * wheelBaseGain;
        float range;
        if (wheel->longitudinalSpeed >= 0.0f) range = 1.0f - value;
        else range = value + 1.0f;
        if (vu0Random() * range < wheelSpeedChance)
            force += (1.0f - value) * wheelSpeedGain * wheel->longitudinalSpeed;
        int surface = params->surfaceIndex[i >> 1][wheel->surface];
        if (surface > 0 &&
            wheel->longitudinalSpeed > 0.0f && wheel->load > 0.0f) {
            float margin = 1.0f - value;
            if (vu0Random() * margin < wheelSurfaceChance)
                force += margin * wheelSurfaceGain * wheel->rollingSpeed;
        }
        force -= value * wheelRestore;
        force -= velocity * wheelDamping;
        velocity += force * car->distanceScale;
        value += velocity * car->distanceScale;
        if (value > 1.0f) {
            value = 1.0f;
            velocity = 0.0f;
        } else if (value < -1.0f) {
            value = -1.0f;
            velocity = 0.0f;
        }
        wheel->wearScale = value;
        wheel->oscillationVelocity = velocity;
    }
}
