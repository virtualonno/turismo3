#ifndef GT3_LOGGER_SESSION_H
#define GT3_LOGGER_SESSION_H

// The course map's image size, and the placement that carries course positions onto it.
struct ReplayMapTransform {
    unsigned int header[4];
    unsigned int width, height;
    float originX, originY, scale, degrees;
};

void projectReplayPoint(ReplayMapTransform *map, float x, float y, float *outX, float *outY);

namespace gt2k_menu {

struct ReplayLap {
    unsigned char header[8];
    int valid, reserved, time;
    unsigned char data[6912 - 20];
};

struct ReplayChannel {
    ReplayLap *laps;
    int state;
};

// A recorded session: up to two cars' laps and how long it ran.
struct ReplayLog {
    unsigned char header[28];
    ReplayChannel channels[2];
    int duration;
    ReplayLap *lap(int channel, int i) { return channels[channel].laps + i; }
};

// One channel's recorded samples as the graph and the sector table read them.
struct SampleSeries {
    char data[320];
    int missing;
};

// GNU v2 virtual calls carry a signed adjustment in each dispatch entry.
struct GraphRace {
    struct Slot {
        short adjust;
        void *(*call)(void *, int);
    };
    Slot *dispatch;

    void *getLog() {
        return reinterpret_cast<void *(*)(void *)>(dispatch[5].call)(reinterpret_cast<char *>(this) + dispatch[5].adjust);
    }
    void *channel(int mask) {
        return dispatch[27].call(reinterpret_cast<char *>(this) + dispatch[27].adjust, mask);
    }
};

struct ReplaySession {
    char data[60];
    GraphRace *control;
};

ReplaySession *getLoggerActive();
void *replayChannel(int secondary);

// The open replay window's graph, held as an address. The original only ever writes it.
extern int replayWindowState;

} // namespace gt2k_menu
#endif
