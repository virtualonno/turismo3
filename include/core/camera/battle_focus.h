#ifndef CORE_CAMERA_BATTLE_FOCUS_H
#define CORE_CAMERA_BATTLE_FOCUS_H

#include "core/camera/camera_battle_watcher.h"
#include "core/camera/shot_state.h"

struct MapCar;
extern "C" int mapCarStatus(MapCar *);
long shotRandomSeed(void);

struct CameraRankWeight {
    float initial, boostChance, battleScale;
};
extern CameraRankWeight cameraRankWeights[6];

struct CameraFocusScore {
    float interest, battle;
    int cooldown;
};

struct CameraBattleFocus {
    CameraFocusScore scores[7];
    unsigned seed;
    int frames;
    signed char target, previous;
    bool pending : 8;

    void reset(const RaceBattleContext *race, int car, int mode);
    void update(const RaceBattleContext *race, const ShotState *shot,
                const CameraBattleWatcher *watcher, int selection);
    void commitTarget(const RaceBattleContext *race, const CameraBattleWatcher *watcher);
};

#endif
