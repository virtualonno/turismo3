#include "core/race/car_physics.h"

void CarEngineSpec::tireDimensions(int axle, float *radius, float *width, float *sidewall) {
    int mm, rim, aspect;
    if (axle == 0) {
        mm = tireWidthStep[0] * 5;
        aspect = tireAspectStep[0];
        rim = rimInches[0];
    } else {
        mm = tireWidthStep[1] * 5;
        aspect = tireAspectStep[1];
        rim = rimInches[1];
        if (!mm) {
            mm = 10;
        }
    }
    float w = mm * 0.001f;
    float r = rim * 0.0254f * 0.5f;
    float h = w * aspect * 0.05f;
    *width = w;
    *sidewall = h;
    *radius = r + h;
}

int CarEngineSpec::driveType(unsigned char *type, unsigned char *axle, float *split, float *torque) {
    int diff;
    *split = 0.0f;
    *torque = 0.0f;
    switch (driveLayout) {
    case 0:
    case 3:
    case 4:
        *type = 0;
        *axle = 1;
        break;
    case 1:
        *type = 1;
        *axle = 0;
        break;
    case 2:
        diff = centerDiff;
        *split = torqueSplit * 0.01f;
        *axle = 1;
        switch (diff) {
        case 0:
            *type = 2;
            *axle = 0;
            break;
        case 1:
            *type = 3;
            break;
        case 2: {
            int setting;
            *type = 4;
            if (torqueSplit >= 50) {
                *split = 1.0f;
            }
            setting = diffSetting;
            setting = setting ? setting : 8;
            *torque = setting * 10 * 9.8f;
            break;
        }
        case 3: {
            int setting;
            *type = 5;
            *split *= 0.35999998f;
            setting = diffSetting;
            setting = setting ? setting : 15;
            *torque = setting * 10 * 9.8f;
            break;
        }
        case 4: {
            int setting;
            *type = 6;
            if (*split != 0.0f) {
                *split = 1.0f / (*split * 100.0f * 0.017453292f);
            }
            setting = diffSetting;
            setting = setting ? setting : 15;
            *torque = setting * 10 * 9.8f;
            break;
        }
        case 7:
            *type = 7;
            break;
        }
        break;
    }
    return *type;
}
