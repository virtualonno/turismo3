#include "core/race/car_physics.h"
#include "core/graphics/ee_math.h"

void calculateWheelSpeedFactors(CarStateSub *state) {
    for (int i = 0; i < 4; ++i) {
        WheelState *wheel = &state->wheels[i];
        float square = wheel->longitudinalSpeed * wheel->longitudinalSpeed;
        square += wheel->lateralSpeed * wheel->lateralSpeed;
        float factor = EeMath::sqrt(square);
        factor *= 1.0f / (180.0f * (1.0f / 3.6f));
        if (factor > 1.0f) factor = 1.0f;
        wheel->bumpScale = factor;
    }
}
