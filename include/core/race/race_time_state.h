#ifndef GT3_CORE_RACE_RACE_TIME_STATE_H
#define GT3_CORE_RACE_RACE_TIME_STATE_H

/* One row of a result list: the car, its total time and its best lap. */
struct RaceTimeState {
    long long field00;
    int field08;
    int maxTimeMs;
    int field10;

    RaceTimeState() { reset(); }
    void reset();
    void clear() {
        field00 = 0;
        field08 = 0;
        maxTimeMs = 359999999;
        field10 = 0;
    }
};

struct LapTimeState {
    int maxTimeMs;
    int field04;
    int field08;
    int field0c;

    LapTimeState() { reset(); }
    void reset();
};

#endif
