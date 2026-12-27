#ifndef CORE_HUD_RACE_BOOSTMETER_H
#define CORE_HUD_RACE_BOOSTMETER_H

#ifdef __GNUG__
#pragma interface
#endif

#ifdef RACE_BOOSTMETER_OWNER
class RaceBoostmeter;

inline void setBoostPressure(RaceBoostmeter *meter, float pressure) {
    reinterpret_cast<RaceMeterBase *>(meter)->value = pressure;
}

inline void setBoostLimit(RaceBoostmeter *meter, float limit) {
    reinterpret_cast<RaceMeterBase *>(meter)->maxValue = limit;
}
#endif

class RaceBoostmeter : public RaceRoundMeterBase {
public:
    int pad_0x48;
    unsigned char enabled;

    RaceBoostmeter();
    virtual ~RaceBoostmeter();

    virtual void draw(void *ctx, int carIndex);
    virtual void drawMeter();
};

#endif
