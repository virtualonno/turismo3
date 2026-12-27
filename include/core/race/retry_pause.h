#ifndef GT3_CORE_RACE_RETRY_PAUSE_H
#define GT3_CORE_RACE_RETRY_PAUSE_H

#include "core/race/pause_menu.h"

// The pause menu of a race that may be run again.
struct PauseMenuWithRetry : public RaceMenuSelectWindow {
    bool confirming; /* the exit question is showing */
    RaceMenuPageWave4 page;
    RaceMenuImageBlinkButtonState buttons[5];
    RaceMenuButtonState *group[3];
    gt2k_menu::Transitive *label;

    PauseMenuWithRetry();
    void showMain();
    void showConfirm();
    void toggleMode();
    void setIconState(bool state);
};

struct RacePauseWithRetry : public PauseBase {
    PauseMenuWithRetry menu;
    int result;

    RacePauseWithRetry();
    virtual ~RacePauseWithRetry();
    virtual void reset();
    virtual int update(Control *control, RaceOrganization *organization);
    virtual void draw(Surface *surface);
};

#endif
