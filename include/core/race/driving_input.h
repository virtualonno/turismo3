#ifndef CORE_RACE_DRIVING_INPUT_H
#define CORE_RACE_DRIVING_INPUT_H

#include "core/system/control.h"

#ifdef __GNUG__
#pragma interface
#endif

struct ControllerSample {
    unsigned char flags, mode;
    signed char shift;
    unsigned char pad;
    short steering, reserved;
    short pedals[4];
};

struct DrivingInput : Control {
    unsigned char controlTail[0x130 - 0xc4];
    int paused;
    int previousPaused;
    int rumbleEnabled;
    int active;
    int activeState;
    int playerSlot;
};

void digitalPedals(ControllerSample *sample, int buttons);
int combinedPedalInput(int a, int b);

#endif
