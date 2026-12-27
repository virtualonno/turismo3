#ifndef GT3_CORE_RACE_DYNAMICS_UPDATES_H
#define GT3_CORE_RACE_DYNAMICS_UPDATES_H

struct RaceDatabaseView;

struct RaceStartInfo {
    unsigned char reserved[40];
    RaceDatabaseView *database;
    unsigned long category;
    unsigned char pad[8];
    int position, limit;
};

#endif
