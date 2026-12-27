#ifndef INCLUDE_GAME_RACEMENUWINDOW_H
#define INCLUDE_GAME_RACEMENUWINDOW_H

#include "game/RaceMenuLayer.h"

#ifdef __cplusplus
struct RaceMenuWindow : public RaceMenuLayer {
    RaceMenuWindow() : anchor(0) {}
    virtual ~RaceMenuWindow() {}
    gt2k_menu::Transitive *anchor;
    void loadWindow(RaceMenuPage *, const char *, const char *);
    void loadAnchor(RaceMenuPage *, const char *);
    void setAnchor(gt2k_menu::Transitive *);

    float width() const;
    float height() const;
    float x() const;
    float y() const;
    void setX(float position);
    void setY(float position);
};
#else
struct RaceMenuWindow {
    struct RaceMenuLayer base;
    void *anchor;
};
#endif

#endif /* INCLUDE_GAME_RACEMENUWINDOW_H */
