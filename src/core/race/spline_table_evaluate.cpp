#include "core/race/engine_params.h"

float SplineTable::evaluate(float value) {
    unsigned int last = count - 1;
    float firstX = x[0];
    float lastX = x[last];
    if (value <= firstX) {
        return y[0];
    }
    if (lastX <= value) {
        return y[last];
    }
    unsigned int low = 0;
    unsigned int high = last;
    while (high - low >= 4) {
        unsigned int middle = (high + low) / 2;
        if (value < x[middle]) {
            high = middle;
        } else {
            if (value == x[middle]) {
                return y[middle];
            }
            low = middle;
        }
    }
    unsigned int i;
    for (i = low; i < high; ++i) {
        if (value < x[i]) {
            break;
        }
    }
    firstX = x[i - 1];
    float y1 = y[i - 1];
    lastX = x[i];
    float y2 = y[i];
    return y1 + (y2 - y1) * (value - firstX) / (lastX - firstX);
}
