#ifndef GT3_CORE_RACE_DISPLAY_RACE_EVENTS_H
#define GT3_CORE_RACE_DISPLAY_RACE_EVENTS_H

#include "core/race/race_event_queue.h"

struct RaceDisplayTarget;

struct SolitaireEntries {
    int count;
};

struct DisplayRaceEvents {
    int header[6];
    SolitaireEntries *entries;
    unsigned char state[92 - 28];
    int countdown;
    unsigned char reserved[112 - 96];
    int twoPlayers;
    unsigned char options[132 - 116];
    RaceEventQueue queue;

    void drain();
    static void dispatch(RaceDisplayTarget *);
    void updateStart();
};

#endif
