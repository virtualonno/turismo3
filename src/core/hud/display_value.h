#ifndef GT3_HUD_DISPLAY_VALUE_H
#define GT3_HUD_DISPLAY_VALUE_H

#include "core/hud/race_display_object.h"

// A RaceValueDisplayBase, which the routines that take it know by this name. A new label
// clears its width as an integer, and the next draw measures it.
struct DisplayValue {
    RaceDisplayObjectBase base;
    unsigned color;
    HudTexEnv *mark;
    int labelWidth;
    char label[32];
    void setText(const char *value);
};

#endif
