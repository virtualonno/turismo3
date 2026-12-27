#include "core/race/sector_times.h"

SectorTimes::SectorTimes() {
    reset();
}

void SectorTimes::reset() {
    for (int i = SectorCount - 1; i >= 0; --i)
        sector[i] = NoRaceTime;
    lap = NoRaceTime;
}

int SectorTimes::updateLap(unsigned int time) {
    if (lap == NoRaceTime || time < lap) {
        lap = time;
        return 1;
    }
    return 0;
}

int SectorTimes::update(const SectorTimes &other) {
    if (lap == NoRaceTime || other.lap < lap) {
        for (int i = 0; i < SectorCount; ++i)
            sector[i] = other.sector[i];
        lap = other.lap;
        return 1;
    }
    return 0;
}

int SectorTimes::sectorDifference(const SectorTimes &other, int index) const {
    return difference(sector[index], other.sector[index]);
}

int SectorTimes::lapDifference(const SectorTimes &other) const {
    return difference(lap, other.lap);
}

int SectorTimes::difference(unsigned int left, unsigned int right) {
    if (left == NoRaceTime || right == NoRaceTime)
        return NoRaceTime;
    return left - right;
}
