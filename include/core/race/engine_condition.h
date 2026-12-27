#ifndef CORE_RACE_ENGINE_CONDITION_H
#define CORE_RACE_ENGINE_CONDITION_H

class CarPhysics;

struct EngineCondition {
    unsigned int odometer;
    float engineDistance;
    float oilDistance;
    float wear;
    unsigned char reserved[16];

    void reset();
    EngineCondition();
    void setOdometer(unsigned int value);
    unsigned int displayDistance();
    float advanceOdometer(float distance);
    void setEngineDistance(float distance);
    void advanceEngine(float distance);
    void startBreakIn();
    void setOilDistance(float distance);
    void advanceOil(float distance);
    int oilWarning();
    float oilWear();
    void setWear(float value);
    void addWear(float value);
    void overhaul();
    void changeOil();
};

class EngineCorrection {
    float breakInStart;
    float breakInLoss;
    float wearStart;
    float wearEnd;
    float wearLoss;
    float oilGainStart;
    float oilGain;
    float oilLimit;
    float oilWarning;

public:
    EngineCorrection();
    void initialize();
    float newEngineDistance();
    float maxEngineDistance();
    float newOilDistance();
    float maxOilDistance();
    float warningDistance();
    float stepDistance(CarPhysics *car);
    float factor(EngineCondition *condition);
};

extern EngineCorrection engineCorrection;

#endif
