#ifndef INCLUDE_GAME_RESULTRANKBAR_H
#define INCLUDE_GAME_RESULTRANKBAR_H

#include "game/ResultBar.h"

#ifdef __cplusplus
#if defined(__GNUG__) && !defined(GT3_RESULT_PANEL_OWNER)
#pragma interface
#endif

#include "game/CarIconItem.h"

struct ResultIcon {
    unsigned char storage[8256];
    void *pixels;
};

struct ResultRankBar : ResultBar {
    gt2k_menu::Item *rank, *name, *time;
    CarIconItem *car;
    char rankText[4];
    char valueText[32];
    char nameText[128];

    ResultRankBar();
#ifndef GT3_RESULT_PANEL_OWNER
    virtual ~ResultRankBar();
#endif
    virtual void draw();
    virtual void update();
    void clear();
    void setName(const char *, const char *);
    void setTime(int, int);
    void setLaps(int, int);
    void setPoints(int, int);
    void setSpeed(float);
    void setRunning();
    void clearTime();
    void setColor(const float *);
    void setIcon(ResultIcon *);
};
#else
struct ResultRankBar {
    struct ResultBar base;
    void *items[4];
    char rankText[4];
    char valueText[32], nameText[128];
};
#endif
#endif
