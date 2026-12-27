#ifndef GT3_CORE_GARAGE_SAVE_SUMMARY_H
#define GT3_CORE_GARAGE_SAVE_SUMMARY_H

// What a memory card save holds. Each kind of summary starts with this word, and its values
// start eight bytes in.
enum SaveKind { SAVE_KIND_GAME, SAVE_KIND_SETTING, SAVE_KIND_REPLAY, SAVE_KIND_GHOST };

// A saved game: the state of the garage and the career.
struct GarageSummary {
    int kind;
    long long money;
    int carCount, license, days;
    float completion;           // in percent
};

// The settings of a car, made for one course.
struct SettingSummary {
    int kind;
    unsigned long carId;
    unsigned long courseId;
    float power;
};

// The replay of a race.
struct SavedReplaySummary {
    int kind;
    int unused04;
    int time;
    unsigned long carId;
    unsigned long courseId;
    int laps;
    float power;
};

// A best lap, a license test or a top speed run.
struct SavedGhostSummary {
    int kind;
    int unused04;
    union {
        int time;
        float speed;            // for the top speed run
    };
    unsigned long carId;
    unsigned long courseId;
    float power;
    float weight;
};

#endif
