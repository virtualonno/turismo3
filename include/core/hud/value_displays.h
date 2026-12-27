#ifndef CORE_HUD_VALUE_DISPLAYS_H
#define CORE_HUD_VALUE_DISPLAYS_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/hud/race_instruments.h"

inline void RaceValueDisplayBase::setFormat(int value) {
    valueFormat = value;
}

#endif
