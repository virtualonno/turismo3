#include "core/race/engine_condition.h"
#include "core/race/race_units.h"

extern "C" void *memset(void *, int, unsigned int);

static const unsigned int maxOdometer = 3999999910U;

void EngineCondition::reset() {
    memset(this, 0, sizeof(*this));
}

EngineCondition::EngineCondition() {
    reset();
}

void EngineCondition::setOdometer(unsigned int value) {
    if (value > maxOdometer) {
        odometer = maxOdometer;
    } else {
        odometer = value;
    }
}

unsigned int EngineCondition::displayDistance() {
    if (raceUnits.distanceUnit != 1) {
        return odometer / 50;
    }
    return odometer / 80;
}

float EngineCondition::advanceOdometer(float distance) {
    if (distance <= 0.0f) {
        return 0.0f;
    }
    int units = (int)distance / 2;
    odometer += units;
    if (odometer >= maxOdometer) {
        odometer = maxOdometer;
        return 0.0f;
    }
    return distance - units * 2;
}

void EngineCondition::setEngineDistance(float distance) {
    if (distance > engineCorrection.maxEngineDistance()) {
        engineDistance = engineCorrection.maxEngineDistance();
    } else {
        engineDistance = distance;
    }
}

void EngineCondition::advanceEngine(float distance) {
    engineDistance += distance;
    if (engineDistance > engineCorrection.maxEngineDistance()) {
        engineDistance = engineCorrection.maxEngineDistance();
    }
}

void EngineCondition::startBreakIn() {
    engineDistance = engineCorrection.newEngineDistance();
}

void EngineCondition::setOilDistance(float distance) {
    if (distance > engineCorrection.maxOilDistance()) {
        oilDistance = engineCorrection.maxOilDistance();
    } else {
        oilDistance = distance;
    }
}

void EngineCondition::advanceOil(float distance) {
    if (oilDistance < 0.0f) {
        oilDistance += distance;
        if (oilDistance >= 0.0f) {
            oilDistance = -engineCorrection.newOilDistance();
        }
    } else {
        oilDistance += distance;
    }
    if (oilDistance > engineCorrection.maxOilDistance()) {
        oilDistance = engineCorrection.maxOilDistance();
    }
}

int EngineCondition::oilWarning() {
    return oilDistance >= engineCorrection.warningDistance();
}

float EngineCondition::oilWear() {
    float limit = engineCorrection.maxOilDistance();
    if (limit == 0.0f) {
        return 1.0f;
    }
    float distance = oilDistance;
    if (distance < 0.0f) {
        distance -= engineCorrection.newOilDistance();
    }
    float ratio = distance / limit;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    }
    return ratio;
}

void EngineCondition::setWear(float value) {
    if (value > 0.8f) {
        wear = 0.8f;
    } else {
        wear = value;
    }
}

void EngineCondition::addWear(float value) {
    wear += value;
    if (wear > 0.8f) {
        wear = 0.8f;
    }
}

void EngineCondition::overhaul() {
    startBreakIn();
}

void EngineCondition::changeOil() {
    setOilDistance(engineCorrection.newOilDistance());
}
