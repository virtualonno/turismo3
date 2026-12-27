#include "core/race/r5900_math.h"
#include "core/race/steer_curve.h"

void initSteerCurve(SteerCurve *curve, int mode, int param) {
    curve->mode = mode;
    switch (mode) {
    case 1: {
        if (param < 1) {
            param = 1;
        } else if (param > 100) {
            param = 100;
        }
        float k = (float)param * 0.01f;
        float t = -(1.0f - k) / (k + k);
        curve->gain = k;
        curve->originX = t;
        curve->originY = -k * t * t;
        break;
    }
    case 2: {
        if (param < 10) {
            param = 10;
        } else if (param > 100) {
            param = 100;
        }
        float k = (float)param * 0.1f;
        float kk = k * k;
        float t = kk - 1.0f;
        float x0 = -(t * t) / (kk * 4.0f);
        curve->gain = k;
        curve->originX = x0;
        curve->originY = -k * eeSqrtf(-x0);
        break;
    }
    default:
        curve->originX = 0.0f;
        curve->originY = 0.0f;
        curve->gain = 0.0f;
        break;
    }
}

float evalSteerCurve(const SteerCurve *curve, float x, float *outSlope) {
    float ax = x;
    if (x < 0.0f) {
        ax = -x;
    }
    float y;
    switch (curve->mode) {
    case 1: {
        float dx = ax - curve->originX;
        y = curve->gain * dx * dx + curve->originY;
        if (outSlope != 0) {
            *outSlope = (curve->gain + curve->gain) * dx;
        }
        break;
    }
    case 2: {
        ax -= curve->originX;
        ax = eeSqrtf(ax);
        y = curve->gain * ax + curve->originY;
        if (outSlope != 0) {
            if (ax < 0.01f) {
                ax = 0.01f;
            }
            *outSlope = curve->gain / (ax + ax);
        }
        break;
    }
    default:
        y = ax;
        if (outSlope != 0) {
            *outSlope = 1.0f;
        }
        break;
    }
    if (x < 0.0f) {
        y = -y;
    }
    return y;
}
