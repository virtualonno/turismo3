#ifndef INCLUDE_GAME_MENUTIREMODEL_H
#define INCLUDE_GAME_MENUTIREMODEL_H

#include "common/types.h"
#include "game/fwd.h"

struct MenuTireModel {
    /* base TireModelBase layout unresolved */
    struct MenuTireModel_vtbl *vt;
};

#endif /* INCLUDE_GAME_MENUTIREMODEL_H */
