#ifndef INCLUDE_GAME_RESULTTITLEBAR_H
#define INCLUDE_GAME_RESULTTITLEBAR_H

#include "common/types.h"
#include "game/fwd.h"

#include "game/ResultBar.h"

#ifdef __cplusplus
#if defined(__GNUG__) && !defined(GT3_RESULT_PANEL_OWNER)
#pragma interface
#endif
struct ResultTitleBar : ResultBar {
    gt2k_menu::Transitive *titles[3];
#ifndef GT3_RESULT_PANEL_OWNER
    virtual ~ResultTitleBar();
#endif
    void load(RaceMenuPage *page);
};
#else
struct ResultTitleBar {
    struct ResultBar base;
    void *titles[3];
};
#endif

#endif /* INCLUDE_GAME_RESULTTITLEBAR_H */
