#ifndef CORE_GARAGE_EVENT_TIMES_H
#define CORE_GARAGE_EVENT_TIMES_H

#include "core/garage/best_rank.h"

struct EventTimes {
    unsigned times[4];
    BestRank best;

    EventTimes();
    void reset();
    int improve(int rank);
    int insert(unsigned time);
};

struct EventTimeSet {
    EventTimeSet();
    void reset();
    EventTimes records[144];

    int difficulty(const char *mode) const;
    EventTimes *lookup(const char *mode, unsigned long course) __asm__("lookup__12EventTimeSetPCci");
    int bestRank(const char *mode, unsigned long course) __asm__("bestRank__12EventTimeSetPCci");
    EventTimes *singleRace(int difficulty, int course);
    void improve(const char *mode, unsigned long course, int rank) __asm__("improve__12EventTimeSetPCcii");
    int insert(const char *mode, int course, unsigned time);
    unsigned timeAt(const char *mode, int course, unsigned index);
    int allCompleted(int difficulty, int count);
    int countTierCompletions();
};

#endif
