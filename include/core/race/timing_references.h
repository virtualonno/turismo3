#ifndef CORE_RACE_TIMING_REFERENCES_H
#define CORE_RACE_TIMING_REFERENCES_H

struct TimingReferences {
    char header[2220];
    unsigned sectors[4], lap;
};

#endif
