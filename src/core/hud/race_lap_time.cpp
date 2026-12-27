#pragma implementation "race_lap_time.h"
#include "core/hud/race_lap_time.h"
#include <string.h>

RaceLapTime::RaceLapTime() {
    this->lapCount = 0;
    this->storedCount = 0;
}

RaceLapTime::~RaceLapTime() {
}

void RaceLapTime::reset(int freeze) {
    this->lapCount = 0;
    this->freezeFlag = freeze;
    if (freeze == 0) {
        this->baseLap = 0;
        this->storedCount = 0;
        this->totalTime = 0;
    }
}

void RaceLapTime::addLap(unsigned int time) {
    this->lapCount++;
    if (this->freezeFlag == 0) {
        this->totalTime += time;
        if (this->storedCount == 1000) {
            this->baseLap++;
            memmove(&this->lapTimes[0], &this->lapTimes[1], sizeof(unsigned int) * 999);
            this->storedCount--;
        }
        this->lapTimes[this->storedCount++] = time;
    }
}

unsigned int RaceLapTime::getLapTime(int lapIndex) const {
    if (lapIndex >= this->baseLap && lapIndex < this->baseLap + this->storedCount) {
        return this->lapTimes[lapIndex - this->baseLap];
    }
    return 0;
}

unsigned int RaceLapTime::getBestTime(int maxCount) const {
    unsigned int best = 0xffffffff;
    if (maxCount < 0 || maxCount >= this->storedCount) {
        maxCount = this->storedCount - 1;
    }
    for (int i = 0; i <= maxCount; i++) {
        if (this->lapTimes[i] < best) {
            best = this->lapTimes[i];
        }
    }
    return best;
}

unsigned int RaceLapTime::getTotalTime() const {
    return this->totalTime;
}

int RaceLapTime::getStoredCount() const {
    return this->storedCount;
}

int RaceLapTime::getBaseLap() const {
    return this->baseLap;
}

int RaceLapTime::getLapCount() const {
    return this->lapCount;
}
