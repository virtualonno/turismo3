#ifndef INCLUDE_GAME_STRINGSDATABASE_H
#define INCLUDE_GAME_STRINGSDATABASE_H

#include "common/types.h"
#include "game/fwd.h"

struct StringsDataBase {
    struct StringsDataBase_vtbl *vt;
};

#endif /* INCLUDE_GAME_STRINGSDATABASE_H */
