#ifndef INCLUDE_GAME_LICENSEPRIZE_H
#define INCLUDE_GAME_LICENSEPRIZE_H

#include "common/types.h"
#include "game/fwd.h"

struct LicensePrize {
    /* base MiniPrize layout unresolved */
    struct LicensePrize_vtbl *vt;
};

#endif /* INCLUDE_GAME_LICENSEPRIZE_H */
