#ifndef GT3_CORE_RACE_RACE_TIME_STATE_H
#define GT3_CORE_RACE_RACE_TIME_STATE_H

/* One row of a result list: the car, its total time and its best lap. */
struct RaceTimeState {
    long long carKey;
    int totalTimeMs;
    int maxTimeMs;
    int didNotFinish;

    RaceTimeState() { reset(); }
    void reset();
    void clear() {
        carKey = 0;
        totalTimeMs = 0;
        maxTimeMs = 359999999;
        didNotFinish = 0;
    }
};

struct LapTimeState {
    int maxTimeMs;
    int carCode;
    int entryFlags;
    int topSpeedBits;

    LapTimeState() { reset(); }
    void reset();
};

#endif
