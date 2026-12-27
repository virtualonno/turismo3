#include "core/race/engine_condition.h"
#include "core/race/car_physics.h"

EngineCorrection::EngineCorrection() {
    initialize();
}

void EngineCorrection::initialize() {
    if (defaultCarOptions.correctionReady) {
        return;
    }
    breakInLoss = defaultCarOptions.breakInLoss * 0.001f;
    breakInStart = -(float)(defaultCarOptions.breakInDistance * 10000);
    wearStart = defaultCarOptions.wearStart * 10000;
    wearEnd = defaultCarOptions.wearDistance * 10000;
    wearLoss = defaultCarOptions.wearLoss * 0.001f;
    wearEnd += wearStart;
    oilGain = defaultCarOptions.newOilGain * 0.001f;
    oilGainStart = -(float)(defaultCarOptions.newOilDistance * 10000);
    oilLimit = (defaultCarOptions.oilDistance + defaultCarOptions.newOilDistance) * 10000;
    oilWarning = defaultCarOptions.oilWarning * 10000;
    defaultCarOptions.correctionReady = 1;
}

float EngineCorrection::newEngineDistance() {
    initialize();
    return breakInStart;
}

float EngineCorrection::maxEngineDistance() {
    initialize();
    return wearEnd;
}

float EngineCorrection::newOilDistance() {
    initialize();
    return -oilLimit;
}

float EngineCorrection::maxOilDistance() {
    initialize();
    return oilLimit;
}

float EngineCorrection::warningDistance() {
    initialize();
    return oilWarning;
}

float EngineCorrection::stepDistance(CarPhysics *car) {
    return car->speed * car->distanceScale;
}

float EngineCorrection::factor(EngineCondition *condition) {
    initialize();
    float distance = condition->engineDistance;
    float power = 1.0f;
    if (distance < breakInStart) {
        power -= breakInLoss;
    } else if (distance < 0.0f) {
        power -= distance * breakInLoss / breakInStart;
    } else if (!(distance <= wearStart)) {
        if (distance < wearEnd) {
            power -= (distance - wearStart) * wearLoss / (wearEnd - wearStart);
        } else {
            power -= wearLoss;
        }
    }
    float oil = condition->oilDistance;
    float boost = 1.0f;
    if (oil < oilGainStart) {
        boost += oilGain;
    } else if (oil < 0.0f) {
        boost += oil * oilGain / oilGainStart;
    }
    return power * boost;
}

EngineCorrection engineCorrection;
