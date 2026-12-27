#ifndef CORE_RACE_UNITS_H
#define CORE_RACE_UNITS_H

struct RaceUnits {
    int distanceUnit;
    int powerUnit;
    int torqueUnit;

    RaceUnits();
    ~RaceUnits();
    void setRegion(int region);
    const char *speedLabel();
    const char *powerLabel();
    const char *torqueLabel();
    const char *distanceLabel();
    const char *shortDistanceLabel();
    float speed(float metresPerSecond);
    float power(float value);
    float torque(float value);
    float distance(float metres);
    int convertDistance(int value, int unit);
};

extern RaceUnits raceUnits;

#endif
