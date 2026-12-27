#ifndef CORE_HUD_RACE_METER_BASE_H
#define CORE_HUD_RACE_METER_BASE_H

#include "core/hud/race_display_object.h"
#include "gt3/edition.h"

class RaceMeterBase : public RaceDisplayObjectBase {
public:
    float value;
    float maxValue;

    RaceMeterBase();
    virtual ~RaceMeterBase() {}

    virtual void drawMeter() __asm__("raceMeterBaseDrawMeter");
    virtual void setValue(float v);
    virtual void setMaxValue(float v);
};

inline void RaceMeterBase::drawMeter() {}
inline void RaceMeterBase::setValue(float v) { value = v; }
inline void RaceMeterBase::setMaxValue(float v) { maxValue = v; }

#endif
