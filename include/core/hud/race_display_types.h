#ifndef GT3_CORE_HUD_RACE_DISPLAY_TYPES_H
#define GT3_CORE_HUD_RACE_DISPLAY_TYPES_H

#include "core/hud/race_display_object.h"

#ifndef CORE_HUD_RACE_DISPLAY_BASE_H
class RaceDisplayBase {
public:
    virtual void initialize(void *race, int layout, int mode) = 0;
};
#endif

#ifndef CORE_HUD_VALUE_DISPLAYS_H
class RaceValueDisplayBase : public RaceDisplayObjectBase {
public:
    virtual ~RaceValueDisplayBase() {}
};
#ifndef GT3_NO_RACE_MESSAGE_CLEAR
#include "core/hud/race_message_clear.h"
#endif
#endif

#endif
