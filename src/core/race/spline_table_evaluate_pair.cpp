#include "core/race/engine_params.h"

int SplineTable::evaluatePair(SplineTable *other, float value, float *first, float *second) {
    unsigned int last = count - 1;
    float *xs = x;
    float *ys = y;
    float *zs = other->y;
    if (value <= xs[0]) {
        *first = ys[0];
        *second = zs[0];
        return 1;
    }
    if (xs[last] <= value) {
        *first = ys[last];
        *second = zs[last];
        return 1;
    }
    unsigned int i;
    for (i = 1; i < last; ++i) {
        if (value < xs[i]) {
            break;
        }
    }
    float x1 = xs[i - 1];
    float y1 = ys[i - 1];
    float x2 = xs[i];

    *first = y1 + (value - x1) * (ys[i] - y1) / (x2 - x1);
    y1 = zs[i - 1];
    float y2 = zs[i];
    *second = y1 + (value - x1) * (y2 - y1) / (x2 - x1);
    return 1;
}
