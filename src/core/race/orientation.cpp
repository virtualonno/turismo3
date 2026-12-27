#include "core/race/orientation.h"
#include "gt3/edition.h"
#include <math.h>

float raceCosine(float angle);
float raceSine(float angle);

static const float pi = 3.14159274f;
static const float turn = 6.28318548f;

#define READ_MAGNITUDE(out, x) do { \
        (out) = fabsf(x); \
    } while (0)

void carAxes(float *right, float *forward, float *up, float pitch, float roll, float heading) {
    float cp = raceCosine(pitch);
    float sp = raceSine(pitch);
    float cr = raceCosine(roll);
    float sr = raceSine(roll);
    float ch = raceCosine(heading);
    float sh = raceSine(heading);
    forward[0] = sh * sr;
    forward[1] = ch * sr;
    forward[2] = -cr;
    right[0] = sh * cr * cp - ch * sp;
    right[1] = ch * cr * cp + sh * sp;
    right[2] = sr * cp;
    up[0] = sh * cr * sp + ch * cp;
    up[1] = ch * cr * sp - sh * cp;
    up[2] = sr * sp;
}

#if GT3_EXTENDED_PHYSICS
// Brings an angle that is several turns out back to within half a turn of zero.
extern "C" float reduceAngle(float angle) {
    float size;
    READ_MAGNITUDE(size, angle);
    float turns = (int)((size + pi) / turn);
    if (angle < 0.0f) {
        return angle + turns * turn;
    }
    return angle + turns * -turn;
}
#endif

float wrapAngle(float angle) {
    if (angle < -pi) {
#if GT3_EXTENDED_PHYSICS
        if (angle < -3.0f * pi) {
            return reduceAngle(angle);
        }
        angle += turn;
#else
        do {
            angle += turn;
        } while (angle < -pi);
#endif
    } else if (angle >= pi) {
#if GT3_EXTENDED_PHYSICS
        if (angle > 3.0f * pi) {
            return reduceAngle(angle);
        }
        angle -= turn;
#else
        do {
            angle -= turn;
        } while (angle >= pi);
#endif
    }
    return angle;
}

float angleDifference(float target, float current) {
    float delta = wrapAngle(target) - wrapAngle(current);
    if (delta >= pi) {
        delta -= turn;
    } else if (delta < -pi) {
        delta += turn;
    }
    return delta;
}

float blendAngles(float weightA, float a, float weightB, float b) {
    a = wrapAngle(a);
    b = wrapAngle(b);
    float delta = a - b;
    if (delta >= pi) {
        b += turn;
    } else if (delta < -pi) {
        a += turn;
    }
    return wrapAngle(weightA * a + weightB * b);
}
