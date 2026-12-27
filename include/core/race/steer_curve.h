#ifndef CORE_RACE_STEER_CURVE_H
#define CORE_RACE_STEER_CURVE_H

// How an input from -1 to 1 is weighted before it steers or brakes: straight through, a
// parabola or a square root. The last two are shifted so that 0 gives 0 and 1 gives 1.
struct SteerCurve {
    int mode;
    float originX;
    float originY;
    float gain;
};

void initSteerCurve(SteerCurve *curve, int mode, int param);
float evalSteerCurve(const SteerCurve *curve, float x, float *outSlope);

#endif
