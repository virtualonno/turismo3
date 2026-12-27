#ifndef GT3_CORE_RACE_REPLAY_PAUSE_H
#define GT3_CORE_RACE_REPLAY_PAUSE_H

#include "core/race/pause_menu.h"

struct ReplayPauseMenu : public RaceMenuSelectWindow {
    RaceMenuPageWave4 page;
    RaceMenuImageBlinkButtonState buttons[3];
    RaceMenuButtonState *group[3];

    ReplayPauseMenu();
};

// The pause screen of a replay; its last button opens the replay options in place of the menu.
struct ReplayPause : public PauseBase {
    ReplayOption view;
    ReplayPauseMenu menu;

    ReplayPause(void *twoPlayer);
    virtual ~ReplayPause();
    virtual void reset();
    void attach(RaceOrganization *organization);
    virtual int update(Control *control, RaceOrganization *organization);
    virtual void draw(Surface *surface);
};

#endif
