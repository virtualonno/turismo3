#include "ps2_hw.h"
#include <eeregs.h>

extern "C" {
/* Resets both VIFs, both vector units and the GIF. */
void pglResetPaths() {
    *VIF0_FBRST = 1;
    *VIF1_FBRST = 1;
    vu0_reset_both_units();
    *GIF_CTRL = 1;
    *GIF_MODE = 4;
    *VIF0_ERR = 6;
    *VIF1_ERR = 6;
}
}
