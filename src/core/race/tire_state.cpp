#include "core/race/dynamics_conductor.h"

void clearTenWords(unsigned *p) {
    p[6] = 0;
    p[7] = 0;
    p[8] = 0;
    p[0] = 0;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    p[4] = 0;
    p[5] = 0;
    p[9] = 0;
}

void initFreshTireState(float *out, const unsigned char *spec, int enabled, int context) {
    (void)context;
    clearTenWords((unsigned *)out);
    if (!enabled) {
        return;
    }
    if (spec[44] == 0) {
        return;
    }
    if (spec[51] >= spec[44]) {
        return;
    }
    if (spec[52] >= spec[45]) {
        return;
    }
    if (spec[49] >= spec[51]) {
        return;
    }
    if (spec[50] >= spec[52]) {
        return;
    }
    if (spec[46] >= spec[45]) {
        return;
    }
    out[6] = (float)spec[44] * 10000.0f;
    out[7] = (float)spec[45] * 0.01f;
    out[8] = (float)(100 - spec[46]) * 0.01f;
    out[0] = -(float)spec[47] * 10000.0f;
    out[1] = (float)spec[48] * 0.01f;
    out[2] = (float)spec[49] * 10000.0f;
    out[3] = (float)spec[50] * 0.01f;
    out[4] = (float)spec[51] * 10000.0f;
    out[5] = (float)spec[52] * 0.01f;
    out[9] = (float)defaultCarOptions.freshTireScale / 100.0f;
}
