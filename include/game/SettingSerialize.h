#ifndef INCLUDE_GAME_SETTINGSERIALIZE_H
#define INCLUDE_GAME_SETTINGSERIALIZE_H

#include "common/types.h"
#include "game/fwd.h"

struct SettingSerialize {
    /* base Serialize__Base layout unresolved */
    struct SettingSerialize_vtbl *vt;
};

#endif /* INCLUDE_GAME_SETTINGSERIALIZE_H */
