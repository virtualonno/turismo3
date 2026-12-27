#ifndef INCLUDE_GAME_RESULTBAR_H
#define INCLUDE_GAME_RESULTBAR_H

#include "game/RaceMenuWindow.h"
#if defined(__GNUG__) && !defined(GT3_RESULT_PANEL_OWNER)
#pragma interface
#endif

#ifdef __cplusplus
struct ResultBar : public RaceMenuWindow {
    ResultBar();
    virtual ~ResultBar();
    virtual void updateAfter(float elapsed);
    virtual void drawAfter(float elapsed);
    virtual void update();
    virtual void draw();

    void setPrevious(RaceMenuWindow *window);
    void setDelay(float seconds);
    void exitAfter(float seconds);
    struct RaceMenuWindow *previous;
    float delay;
};
#else
struct ResultBar {
    struct RaceMenuWindow base;
    struct RaceMenuWindow *previous;
    float delay;
};
#endif

#endif /* INCLUDE_GAME_RESULTBAR_H */
