#ifndef INCLUDE_GAME_RESULTIMPLEMENTRECORDS_H
#define INCLUDE_GAME_RESULTIMPLEMENTRECORDS_H

#include "common/types.h"
#include "game/fwd.h"

struct ResultImplementRecords {
    /* base RaceResultBase layout unresolved */
    struct ResultImplementRecords_vtbl *vt;
};

#endif /* INCLUDE_GAME_RESULTIMPLEMENTRECORDS_H */
