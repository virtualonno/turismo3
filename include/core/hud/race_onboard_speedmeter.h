#ifndef CORE_HUD_RACE_ONBOARD_SPEEDMETER_H
#define CORE_HUD_RACE_ONBOARD_SPEEDMETER_H

#if defined(__GNUG__) && defined(CORE_HUD_RACE_DISPLAY_H)
#pragma interface
#endif

class RaceOnboardSpeedmeter : public RaceRoundMeter {
public:
    RaceOnboardSpeedmeter();
    virtual ~RaceOnboardSpeedmeter();

    void setMaxSpeed(float maxSpeed, int isMph);
};

#endif
