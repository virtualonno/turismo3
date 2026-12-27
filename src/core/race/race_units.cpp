#include "core/race/race_units.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

RaceUnits::RaceUnits() {
    setRegion(GT3_DEFAULT_UNITS_REGION);
}

RaceUnits::~RaceUnits() {
}

void RaceUnits::setRegion(int region) {
    switch (region) {
    case 1:
    case 5:
        distanceUnit = 0;
        powerUnit = 0;
        torqueUnit = 0;
        break;
    case 2:
        distanceUnit = 1;
        powerUnit = 1;
        torqueUnit = 1;
        break;
    case 3:
    case 6:
#if GT3_CONVERTED_UNITS
    case 7:
#endif
        distanceUnit = 0;
        powerUnit = 2;
        torqueUnit = 0;
        break;
    case 4:
        distanceUnit = 0;
        powerUnit = 3;
        torqueUnit = 0;
        break;
    case 0:
    default:
        distanceUnit = 0;
        powerUnit = 4;
        torqueUnit = 2;
        break;
    }
}

const char *RaceUnits::speedLabel() {
    switch (distanceUnit) {
    case 0: return "km/h";
    case 1: return "mph";
    default: return "VVV";
    }
}

const char *RaceUnits::powerLabel() {
    switch (powerUnit) {
    case 0: return "PS";
    case 1: return "HP";
    case 2: return "BHP";
    case 3: return "CV";
    case 4: return "kW";
    default: return "PPP";
    }
}

const char *RaceUnits::torqueLabel() {
    switch (torqueUnit) {
    case 0: return "kgf.m";
    case 1: return "ft.lb";
    case 2: return "NM";
    default: return "TTT";
    }
}

const char *RaceUnits::distanceLabel() {
    switch (distanceUnit) {
    case 0: return "km";
    case 1: return "miles";
    default: return "DDD";
    }
}

const char *RaceUnits::shortDistanceLabel() {
    switch (distanceUnit) {
    case 0: return "m";
    case 1: return "miles";
    default: return "DDD";
    }
}

float RaceUnits::speed(float metresPerSecond) {
    switch (distanceUnit) {
    case 0: return metresPerSecond * 3.6f;
    case 1: return metresPerSecond * 3.6f * 0.62139f;
    default: return metresPerSecond;
    }
}

float RaceUnits::power(float value) {
    switch (powerUnit) {
    case 0: return value;
    case 1:
    case 2:
    case 3: return value * 0.98619f;
    case 4: return value * 0.7355f;
    default: return value;
    }
}

float RaceUnits::torque(float value) {
    switch (torqueUnit) {
    case 0: return value;
    case 1: return value * 7.2329f;
    case 2: return value * 9.8f;
    default: return value;
    }
}

float RaceUnits::distance(float metres) {
    switch (distanceUnit) {
    case 0: return metres * 0.001f;
    case 1: return metres * 0.00062139f;
    default: return metres * 0.001f;
    }
}

int RaceUnits::convertDistance(int value, int unit) {
    if (distanceUnit == 0) {
        if (unit == 0) {
            return value;
        }
        return (int)(value * 1.609f + 0.5f);
    }
    if (unit == 1) {
        return value;
    }
    return (int)(value * 0.62139f + 0.5f);
}

RaceUnits raceUnits;
