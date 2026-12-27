#include "core/race/dynamics_conductor.h"

void GhostInput::clear() {
    data[0] = 0;
    data[1] = 0;
    data[2] = 0;
    short *axes = (short *)data;
    axes[2] = 0;
    axes[3] = 0;
    axes[4] = 0;
    axes[5] = 0;
    axes[7] = 0;
    axes[6] = 0;
    data[3] = 0;
}
