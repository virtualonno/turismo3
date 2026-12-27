#ifndef INCLUDE_GAME_RESULTTERMBAR_H
#define INCLUDE_GAME_RESULTTERMBAR_H

#include "common/types.h"
#include "game/fwd.h"

#include "game/ResultBar.h"

#ifdef __cplusplus
#if defined(__GNUG__) && !defined(GT3_RESULT_PANEL_OWNER)
#pragma interface
#endif
struct ResultTermBar : ResultBar {
#ifndef GT3_RESULT_PANEL_OWNER
    virtual ~ResultTermBar();
#endif
    void load(RaceMenuPage *page);
};
#else
struct ResultTermBar {
    struct ResultBar base;
};
#endif

#endif /* INCLUDE_GAME_RESULTTERMBAR_H */
