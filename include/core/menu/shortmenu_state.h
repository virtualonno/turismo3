#ifndef GT3_CORE_MENU_SHORTMENU_STATE_H
#define GT3_CORE_MENU_SHORTMENU_STATE_H

#include "core/race/race_time_state.h"

/* What a short menu shows and allows, and the item that closed it. */
struct ShortMenuTextState {
    int mode;
    bool exitDisabled;
    bool settingDisabled;
    bool freeSessionDisabled;
    bool flag;
    bool ghostRecorded;
    bool loggerEnabled;
    bool ghostEnabled;
    bool replayEnabled;
    int totalTime;
    float topSpeed;
    int totalLapCount;
    int lapIndex;
    void *page;
    RaceTimeState results[6];
    LapTimeState laps[12];

    ShortMenuTextState() {
        page = 0;
        settingDisabled = false;
        exitDisabled = false;
        flag = false;
        freeSessionDisabled = false;
        ghostRecorded = false;
        loggerEnabled = false;
        ghostEnabled = false;
        replayEnabled = false;
        totalTime = 359999999;
        lapIndex = -1;
        totalLapCount = -1;
    }
    void enableReplay() { replayEnabled = true; }
    void enableGhost() { ghostEnabled = true; }
    void enableLogger() { loggerEnabled = true; }
    void disableReplay() { replayEnabled = false; }
    void disableGhost() { ghostEnabled = false; }
    void disableLogger() { loggerEnabled = false; }
    void setGhostRecorded(bool recorded) { ghostRecorded = recorded; }
    void setGhostKept(bool kept) { flag = kept; }
    void setTopSpeed(float speed) { topSpeed = speed; }
    void setTotalTime(int time) { totalTime = time; }
    bool isGhostRecorded() const { return ghostRecorded; }
    bool isGhostKept() const { return flag; }
    void setPage(void *shown) { page = shown; }
    void setLap(int index, const LapTimeState &lap) { laps[index] = lap; }
    void disableExit() { exitDisabled = true; }
    void disableFreeSession() { freeSessionDisabled = true; }
    void clearResults() {
        for (int i = 0; i < 6; ++i) results[i].clear();
    }
};

namespace gt2k_menu {

struct ShortmenuDefinition {
    const char *panel;
    const char *name;
    int sound;
};

int runShortMenu(ShortmenuDefinition *menu, ShortMenuTextState *text, int target, int flag, const char *param);

} // namespace gt2k_menu

#endif
