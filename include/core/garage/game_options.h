#ifndef CORE_GARAGE_GAME_OPTIONS_H
#define CORE_GARAGE_GAME_OPTIONS_H

#include "gt3/edition.h"

namespace gt2k_game {

/* What the option pages set, named after their items. A switch is 1 for on. GarageStatusCopy
   starts with the same words. */
struct GameOptions {
    int widescreen;
    int menuBgm, menuSe;
    int raceBgm, raceSe;
    int vibration1p, vibration2p;
    int raceLaps, tireDamage;
    int automaticGears;
    int ghost;
    int splitRaceLaps, splitTireDamage, splitHandicap;
    int splitBoost;                             // none, low or high
    int steeringAssist1p, forceFeedback1p;      // five assist types
    int steeringAssist2p, forceFeedback2p;
    int replayDisplay;                          // a bit per display item
    int replayScreenLayout;                     // keep the race's layout in a replay
    int replayBgm, replaySe;
    int assistAsm, assistTcs;
#if GT3_SCREEN_POSITION_ADJUST
    int screenAdjustH, screenAdjustV;           // the picture's position
#endif
};

} // namespace gt2k_game

#endif
