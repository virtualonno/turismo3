#include "core/graphics/text_state.h"

extern "C" {
void pgluSetFactor4f(int target, float x, float y, float z, float w);

void pgluSetFactor(int target, float value) {
    pgluSetFactor4f(target, value, value, value, 1.0f);
}

void pgluSetFactor3f(int target, float x, float y, float z) {
    pgluSetFactor4f(target, x, y, z, 1.0f);
}

/* Targets 0 and 1 set the first two color factors alone and 2 sets both. */
void pgluSetFactor4f(int target, float x, float y, float z, float w) {
    TextState *state = &textState;
    switch (target) {
    case 0:
    case 2:
        state->factors[0] = x;
        state->factors[1] = y;
        state->factors[2] = z;
        state->factors[3] = w;
        if (target == 0) break;
    case 1:
        state->factors[4] = x;
        state->factors[5] = y;
        state->factors[6] = z;
        state->factors[7] = w;
        break;
    case 3:
        state->factors[12] = x;
        state->factors[13] = y;
        state->factors[14] = z;
        state->factors[15] = w;
        break;
    case 4:
        state->factors[8] = x;
        state->factors[9] = y;
        state->factors[10] = z;
        state->factors[11] = w;
        break;
    }
}
}
