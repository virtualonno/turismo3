#ifndef CORE_HUD_LICENSE_TEST_DISPLAY_H
#define CORE_HUD_LICENSE_TEST_DISPLAY_H

#include "core/hud/license_display_state.h"
#include "core/race/race_event_queue.h"

class RaceBasic;

struct LicenseRace {
    char settings[64];
    int grade;
    int time;
    char state[132 - 72];
    RaceEventQueue events;
};

// The race display of a license test: it runs the result or failure messages
// once the test ends and keeps the ordinary race notices off.
struct LicenseTestDisplay : LicenseDisplayState {
    enum State {
        Running,
        BeginResult, ShowResult,
        BeginFailure, ShowFailure,
        BeginFinish, Finish
    };

    void changeState(State next) { setFlag(ExaminationStatus::State, next); }
    void restartPhase() { status.flags[ExaminationStatus::Phase] = 0; }

    void initialize(RaceBasic *race, int layout, int mode);
    void update();
    void showRaceFinish(LicenseRace *race);
    void showNoticeTime(int time);
    void setFlag0(int enabled);
    void setFlag1(int enabled);
    void setFlag2(int enabled);
    void setFlag3(int enabled);
    void setFlag4(int enabled);
};

#endif
