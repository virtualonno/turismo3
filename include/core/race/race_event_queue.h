#ifndef GT3_RACE_EVENT_QUEUE_H
#define GT3_RACE_EVENT_QUEUE_H

#include "gt3/edition_manifest.h"

class RaceEventQueue {
    friend class RaceOrganization;
    friend struct RaceBase;
    friend struct ErrorEventView;
    friend struct DisplayRaceEvents;
    friend struct HudRaceState;
    friend class RaceDisplayEventBase;
    friend struct PitRaceEvents;
    friend struct ResultEventHandler;

    struct Event {
        short type;
        unsigned short lifetime;
        int value;
    };

    Event events[256];
    unsigned char counts[GT3_RACE_EVENT_COUNT];
    int size;

    void clear();
    void remove(int index);
    int find(int type, int *value, int consume);

public:
    RaceEventQueue();
    void post(int type, int value, int lifetime);
    void tick();
    virtual ~RaceEventQueue();
    int peek(int type, int *value, int occurrence) const;
    int count(int type) const;
    void reset();

    // The last event types are numbered from the end of the regional list.
    enum {
        TestMessage = GT3_RACE_EVENT_COUNT - 1,
        ReplayFinished = GT3_RACE_EVENT_COUNT - 2,
        MusicChange = GT3_RACE_EVENT_COUNT - 4
    };
};

#endif
