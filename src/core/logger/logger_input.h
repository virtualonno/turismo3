#ifndef GT3_CORE_LOGGER_LOGGER_INPUT_H
#define GT3_CORE_LOGGER_LOGGER_INPUT_H

#include "core/race/race_input.h"

struct RaceInput : Control {
    GhostRecordSlot replay;
    int input[9];

    RaceInput() __asm__("__15RaceInputHeader");
    RaceInput(int mode) __asm__("__15RaceInputHeaderi");
    virtual ~RaceInput() __asm__("_$_15RaceInputHeader");
    virtual void finishFrame() __asm__("mapButtons__18MappedDrivingInput");
    virtual int raceInputStatus() __asm__("raceInputStatus__Fv");
};

namespace gt2k_menu {

// Drives the replay cameras while the logger is open.
struct LoggerInput : RaceInput {
    LoggerInput();
    virtual ~LoggerInput();
    void requestCameraChange();
};

} // namespace gt2k_menu

#endif
