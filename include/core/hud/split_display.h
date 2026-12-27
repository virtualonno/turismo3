#ifndef CORE_HUD_SPLIT_DISPLAY_H
#define CORE_HUD_SPLIT_DISPLAY_H

#include "core/hud/display_bank.h"
#include "core/hud/race_display_base.h"

// One display for each half of the screen, and the half being drawn.
struct SplitDisplay {
    const void *dispatch;
    unsigned char screens[2][raceDisplayBankSize];
    int active;

    void select(int player) { active = player; }
    RaceDisplayBase *screen(int player) { return reinterpret_cast<RaceDisplayBase *>(screens[player]); }
};

#endif
