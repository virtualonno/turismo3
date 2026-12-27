#ifndef GT3_CORE_RACE_REPLAY_SNAPSHOTS_H
#define GT3_CORE_RACE_REPLAY_SNAPSHOTS_H

struct ReplaySnapshot {
    unsigned char reserved[2], flag, phase;
    int frame;
    unsigned code;
    float fraction;
    unsigned char payload[6912 - 16];
};

#endif
