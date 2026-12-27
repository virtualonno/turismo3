#ifndef GT3_CORE_HUD_RACE_HUD_TYPES_H
#define GT3_CORE_HUD_RACE_HUD_TYPES_H

#include "core/hud/race_display_object.h"
#include "core/hud/race_meter_base_type.h"

#ifndef CORE_HUD_RACE_TACHOMETER_H
class RaceRoundTachometerBase : public RaceMeterBase {
public:
    virtual ~RaceRoundTachometerBase();
};

class RaceOnboardTachometer : public RaceRoundTachometerBase {
public:
    virtual ~RaceOnboardTachometer() {}
};

class RaceRemoteTachometer : public RaceRoundTachometerBase {
public:
    virtual ~RaceRemoteTachometer() {}
};
#endif

#ifndef CORE_HUD_RACE_METER_H
class RaceRoundMeter : public RaceMeterBase {
public:
    virtual ~RaceRoundMeter();
};
#endif

#ifndef CORE_HUD_RACE_ONBOARD_SPEEDMETER_H
class RaceOnboardSpeedmeter : public RaceRoundMeter {
public:
    virtual ~RaceOnboardSpeedmeter() {}
};
#elif !defined(RACE_ONBOARD_SPEEDMETER_OWNER)
inline RaceOnboardSpeedmeter::~RaceOnboardSpeedmeter() {}
#endif

#include "core/hud/race_minimap_type.h"

#endif
