#ifndef CORE_HUD_RACE_LAP_TIME_H
#define CORE_HUD_RACE_LAP_TIME_H

#ifdef __GNUG__
#pragma interface
#endif

class RaceLapTime {
public:
    int freezeFlag;
    int lapCount;
    int baseLap;
    int storedCount;
    unsigned int totalTime;
    unsigned int lapTimes[1000];

    RaceLapTime();
    virtual ~RaceLapTime();

    void reset(int freeze);
    void addLap(unsigned int time);
    unsigned int getLapTime(int lapIndex) const;
    unsigned int getBestTime(int maxCount) const;
    unsigned int getTotalTime() const;
    int getStoredCount() const;
    int getBaseLap() const;
    int getLapCount() const;
};

#endif
