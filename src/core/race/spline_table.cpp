#include "core/race/engine_params.h"

int SplineTable::setCount(int size) {
    count = size;
    return 1;
}

int SplineTable::setX(float *values) {
    x = values;
    return 1;
}

int SplineTable::setY(float *values) {
    y = values;
    return 1;
}

int SplineTable::initialize(int size, float *xs, float *ys, int a, int b) {
    int ok = setCount(size);
    int xValid = setX(xs);
    ok = (ok != 0) & (xValid != 0);
    int yValid = setY(ys);
    ok = (ok != 0) & (yValid != 0);
    flags[0] = 0;
    flags[1] = 0;
    return ok;
}
