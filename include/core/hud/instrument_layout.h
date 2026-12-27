#ifndef CORE_HUD_INSTRUMENT_LAYOUT_H
#define CORE_HUD_INSTRUMENT_LAYOUT_H

#include "core/hud/race_display.h"

// Each layout ends in a null member pointer; non-null entries encode
// their byte displacement in RaceDisplay plus one.
typedef RaceDisplayObjectBase RaceDisplay::*Instrument;

struct InstrumentLayout {
    Instrument member;
    short x, y, width, height;
    unsigned char alignX, alignY;
};

extern InstrumentLayout onboardLayout[], remoteLayout[];

#endif
