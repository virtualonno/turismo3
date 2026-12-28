#ifndef CORE_CAMERA_CAMERA_BATTLE_WATCHER_H
#define CORE_CAMERA_CAMERA_BATTLE_WATCHER_H

struct RaceCarPhysics {
    char physicsState[0x1465];
    signed char rank;

    float getInterpolatedX(float dt) const;
    float getInterpolatedY(float dt) const;
    float getInterpolatedZ(float dt) const;
};

struct RaceCarEntry {
    char entryHeader[0x18];
    RaceCarPhysics *physics;
};

struct RaceCarList {
    int count;
    int capacity;
    RaceCarEntry **cars;
};

struct RaceBattleContext {
    char orgHeader[0x18];
    RaceCarList *carList;
};

struct CameraCarRelationTable {
    char tableHeader[0x84];
    unsigned char relation[8][8];
};

struct CameraBattleDirector {
    char conductorState[0xba34];
    CameraCarRelationTable relations;
};

struct CameraBattleSlot {
    short active;
    short changed;
    signed char targetCar;
    signed char state;
    short stateFrames;
    signed char prevTargetCar;
    signed char prevState;
    short sinceChangeFrames;

    void reset();
    void savePrev();
    void tickSinceChange();
    void setIdle();
    void setApproaching(int car);
    void setBattling(int car);
    void setFollowing(int car);
    int hasChanged() const { return changed == 1; }
    int getActiveTarget() const;
};

class CameraBattleWatcher {
public:
    CameraBattleSlot slots[8];
    int cooldown[7];
    int pairMatrix[7][7];
    short rankToCar[7];
    short carToRank[7];
    short prevRankToCar[7];
    short prevCarToRank[7];

    void reset();
    int findBestRival(const RaceCarList *carList, int carIdx, int minForwardRel, int minBackwardRel) const;
    void update(const RaceBattleContext *raceCtx, const CameraBattleDirector *director, int locked);
};

float calcCarDistanceSq(const RaceCarList *carList, int carA, int carB);
int evalCarRelation(const RaceCarList *carList, const CameraCarRelationTable *relations, int carA, int carB);

#endif
