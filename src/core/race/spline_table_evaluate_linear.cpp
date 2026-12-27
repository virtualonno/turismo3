#include "core/race/engine_params.h"

float SplineTable::evaluateLinear(float value) {
    unsigned int last = count - 1;
    float firstX = x[0];
    float lastX = x[last];
    if (value <= firstX) {
        return y[0];
    }
    if (lastX <= value) {
        return y[last];
    }
    unsigned int i;
    for (i = 1; i < last; ++i) {
        if (value < x[i]) {
            break;
        }
    }
    firstX = x[i - 1];
    float y1 = y[i - 1];
    lastX = x[i];
    float y2 = y[i];
    return y1 + (value - firstX) * (y2 - y1) / (lastX - firstX);
}
