#ifndef CORE_RACE_BEST_TIME_H
#define CORE_RACE_BEST_TIME_H

// A time not yet set: 99:59:59.999 in milliseconds.
enum { NoRaceTime = 0x157529ff };

class BestTime {
    unsigned int time;

public:
    BestTime();
    int update(unsigned int candidate);
};

#endif
