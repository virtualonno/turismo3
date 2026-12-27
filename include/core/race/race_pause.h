#ifndef GT3_CORE_RACE_RACE_PAUSE_H
#define GT3_CORE_RACE_RACE_PAUSE_H

#include "core/race/pause_menu.h"

// Continue or exit; leaving the race asks once more.
struct PauseMenu : public RaceMenuSelectWindow {
    bool confirming; /* the exit question is showing */
    RaceMenuPageWave4 page;
    RaceMenuImageBlinkButtonState buttons[4];
    RaceMenuButtonState *group[2];
    gt2k_menu::Transitive *label;

    PauseMenu();
    void showMain();
    void showConfirm();
    void toggleMode();
};

struct RacePause : public PauseBase {
    PauseMenu menu;
    int result;

    RacePause();
    virtual ~RacePause();
    virtual void reset();
    virtual int update(Control *control, RaceOrganization *organization);
    virtual void draw(Surface *surface);
};

#endif
