#ifndef CORE_RACE_SECTOR_TIMES_H
#define CORE_RACE_SECTOR_TIMES_H

#include "core/race/best_time.h"

// The four sector times of a lap and the lap itself, in milliseconds.
class SectorTimes {
    enum { SectorCount = 4 };
    unsigned int sector[SectorCount];
    unsigned int lap;

public:
    SectorTimes();
    void reset();
    int updateLap(unsigned int time);
    int update(const SectorTimes &other);
    static int difference(unsigned int left, unsigned int right);
    void setSector(int index, unsigned int time);
    int compare(const SectorTimes &best) const;
    int sectorDifference(const SectorTimes &other, int index) const;
    int lapDifference(const SectorTimes &other) const;
};

#endif
