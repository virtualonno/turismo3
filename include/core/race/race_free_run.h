#ifndef CORE_RACE_RACE_FREE_RUN_H
#define CORE_RACE_RACE_FREE_RUN_H

class RaceCourse;
class RaceEntryBase;
struct GhostRace;

struct RaceGhostFlags {
    int position;
    int time;
    int laps;
    int finished;
};

struct RaceEvents {
    void post(int event, int a, int b);
    int read(int type, unsigned int *message, int flags);
    int at(int type, unsigned int *message, int index);
};

struct RaceFreeRun {
    unsigned char orgHeader[0x18];
    RaceEntryBase *grid;
    unsigned char gridTail[0xc];
    void *event;
    unsigned char eventTail[0xc];
    RaceCourse *course;
    GhostRace *ghostManager;
    RaceGhostFlags ghostFlags;
    unsigned char ghostTail[0x1c];
    int raceOptionOne;
    int isPlayback;
    int isAutoDrive;
    int result;
    int resultOptionOne;
    int resultOptionTwo;
    RaceEvents events;

    void onGhostRecord(int mode, int shareActivity);
};

#endif
