#ifndef GT3_CORE_MENU_SHORTMENU_OPTION_ITEMS_H
#define GT3_CORE_MENU_SHORTMENU_OPTION_ITEMS_H

namespace gt2k_menu {

struct OptionMultiSpec {
    void *apply;
    int value;

    OptionMultiSpec(void *fn, int val) : apply(fn), value(val) {}
};

struct OptionSliderSpec {
    int min;
    int max;
    int value;
    int step;
    void *apply;
    int flags;
    int activeFirst;
    int activeEnd;

    OptionSliderSpec(int lo, int hi, int val, int st, void *fn, int fl)
        : min(lo), max(hi), value(val), step(st), apply(fn), flags(fl), activeFirst(0), activeEnd(0) {}
};

struct ShortmenuOptionState {
    unsigned char menuPrefix[0xe5c];
    int menuBgmOff;
    int menuSeOff;
    int raceBgmOff;
    int raceSeOff;
    int vibration1pOff;
    int vibration2pOff;
    int raceLaps;
    int tireDamageOff;
    int gearTypeOff;
    int ghostTypeOff;
    int splitRaceLaps;
    int splitTireDamageOff;
    int splitHandicap;
    int splitBoost;
    int steeringAssist1p;
    int steeringForce1pOff;
    int steeringAssist2p;
    int steeringForce2pOff;
    unsigned char steeringTail[0xeac - 0xea4];
    int replayBgmOff;
    int replaySeOff;
    int assistAsmOff;
    int assistTcsOff;
};

// Value callbacks of the sliders.
int setRaceLaps(ShortmenuOptionState *state, int laps);
int setSplitRaceLaps(ShortmenuOptionState *state, int laps);
int setSplitHandicap(ShortmenuOptionState *state, int handicap);

// Choice callbacks. The state keeps "off" flags: choice 1 is on, and clears the flag.
void setMenuBgm(ShortmenuOptionState *state, int choice);
void setMenuSe(ShortmenuOptionState *state, int choice);
void setRaceBgm(ShortmenuOptionState *state, int choice);
void setRaceSe(ShortmenuOptionState *state, int choice);
void setReplayBgm(ShortmenuOptionState *state, int choice);
void setReplaySe(ShortmenuOptionState *state, int choice);
void setVibration1p(ShortmenuOptionState *state, int choice);
void setVibration2p(ShortmenuOptionState *state, int choice);
void setTireDamage(ShortmenuOptionState *state, int choice);
void setSplitTireDamage(ShortmenuOptionState *state, int choice);
void setSplitBoost(ShortmenuOptionState *state, int choice);
void setSteeringAssist1p(ShortmenuOptionState *state, int choice);
void setSteeringForce1p(ShortmenuOptionState *state, int choice);
void setSteeringAssist2p(ShortmenuOptionState *state, int choice);
void setSteeringForce2p(ShortmenuOptionState *state, int choice);
void setGearType(ShortmenuOptionState *state, int choice);
void setAssistAsm(ShortmenuOptionState *state, int choice);
void setAssistTcs(ShortmenuOptionState *state, int choice);
void setGhostType(ShortmenuOptionState *state, int choice);

OptionSliderSpec makeRaceLapsSlider(const ShortmenuOptionState *state);
OptionSliderSpec makeSplitRaceLapsSlider(const ShortmenuOptionState *state);
OptionSliderSpec makeSplitHandicapSlider(const ShortmenuOptionState *state);

OptionMultiSpec makeMenuBgmItem(const ShortmenuOptionState *state);
OptionMultiSpec makeMenuSeItem(const ShortmenuOptionState *state);
OptionMultiSpec makeRaceBgmItem(const ShortmenuOptionState *state);
OptionMultiSpec makeRaceSeItem(const ShortmenuOptionState *state);
OptionMultiSpec makeReplayBgmItem(const ShortmenuOptionState *state);
OptionMultiSpec makeReplaySeItem(const ShortmenuOptionState *state);

OptionMultiSpec makeVibration1pItem(const ShortmenuOptionState *state);
OptionMultiSpec makeVibration2pItem(const ShortmenuOptionState *state);
OptionMultiSpec makeSteeringAssist1pItem(const ShortmenuOptionState *state);
OptionMultiSpec makeSteeringForce1pItem(const ShortmenuOptionState *state);
OptionMultiSpec makeSteeringAssist2pItem(const ShortmenuOptionState *state);
OptionMultiSpec makeSteeringForce2pItem(const ShortmenuOptionState *state);

OptionMultiSpec makeTireDamageItem(const ShortmenuOptionState *state);
OptionMultiSpec makeSplitTireDamageItem(const ShortmenuOptionState *state);
OptionMultiSpec makeSplitBoostItem(const ShortmenuOptionState *state);
OptionMultiSpec makeGearTypeItem(const ShortmenuOptionState *state);
OptionMultiSpec makeAssistAsmItem(const ShortmenuOptionState *state);
OptionMultiSpec makeAssistTcsItem(const ShortmenuOptionState *state);
OptionMultiSpec makeGhostTypeItem(const ShortmenuOptionState *state);
OptionMultiSpec makeWideModeItem(const ShortmenuOptionState *state);

} // namespace gt2k_menu

#endif
