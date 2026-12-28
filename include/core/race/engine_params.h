#ifndef CORE_RACE_ENGINE_PARAMS_H
#define CORE_RACE_ENGINE_PARAMS_H

#include "core/race/engine_condition.h"

struct SplineTable {
    short count;
    unsigned char flags[2];
    float *x;
    float *y;

    int setCount(int size);
    int setX(float *values);
    int setY(float *values);
    int initialize(int size, float *xs, float *ys, int a, int b);
    float evaluate(float value);
    float evaluateLinear(float value);
    int evaluatePair(SplineTable *other, float value, float *first, float *second);
};

class EngineParams;

class CarEquipments;
struct TransmissionParams;
struct GearGraph;
struct EngineGraph;

struct TireCurveSpec {
    unsigned char count;
    unsigned char x[6], y[6];
};

struct TireSurfaceSpec {
    unsigned char surfaceId, angle;
    unsigned char surfaceCurves[73];
    unsigned char response[16];
    unsigned char responseTail[3];
    TireCurveSpec curve;
    unsigned char curveTail[5];
};

struct CarEngineSpec {
    unsigned short ratedPower;
    unsigned char ratedPowerPad;
    unsigned char powerRpmHundreds;
    unsigned short ratedTorque;
    unsigned char ratedTorquePad;
    unsigned char torqueRpmHundreds;
    unsigned short ratedSpeed;
    unsigned char reservedHeader[6];
    unsigned char mode, modePad, enabled;
    unsigned char enabledPad[3];
    short dragAreaRaw;
    unsigned char casterAngle;
    unsigned char casterPad;
    short wheelbaseMm, frontAxleMm, rearAxleMm;
    short bodyWidthMm, bodyHeightMm, axleBaseMm, trackMm[2];
    short massKg;
    unsigned char frontWeightPercent;
    unsigned char hasAero;
    unsigned char yawInertiaHundreds, pitchInertiaHundreds, rollInertiaHundreds;
    unsigned char gravityHeightRaw;
    unsigned char dragPercent, liftPercent[2];
    unsigned char maxSteerDeg;
    unsigned char tireGripRaw[2];
    unsigned char camber[2];
    unsigned char dampers[2][16];
    unsigned char camberRaw[2];
    unsigned char heightLimit[2];
    unsigned char springPercent[2];
    unsigned char toeRaw[2];
    signed char toe[2];
    unsigned char height[2];
    unsigned char bumpHeightMm[2];
    signed char wheelOffset[2];
    unsigned short flywheelInertiaRaw;
    unsigned short flywheelRaw;
    unsigned char idleRpmTens;
    unsigned char redlineHundreds;
    unsigned char shiftRpmHundreds;
    unsigned char numPoints;
    unsigned char rpmPoints[16];
    short torqueRaw[16];
    unsigned short baseScaleRaw;
    unsigned short endScaleRaw;
    unsigned char startScaleRaw;
    unsigned char boostLimitTenths;
    unsigned char boostType[2];
    unsigned char boostRpmHundreds[2];
    unsigned char boostTenths[2];
    unsigned char responseTenths[2];

    unsigned char boostTail[2];
    unsigned char driveLayout;
    unsigned char centerDiff;
    unsigned char torqueSplit;
    unsigned char diffSetting;
    short ratios[8];
    short finalDrive;
    unsigned char gearCount;
    unsigned char shiftMarginTens;
    unsigned char autoGearing;
    unsigned char topSpeedTens;
    unsigned char engagementByte;
    unsigned char weightKg;
    short wheelMassRaw[2];
    short wheelInertiaRaw[2];
    unsigned char diffCode[2];
    unsigned char diffInitial[2];
    unsigned char diffAccel[2];
    unsigned char diffDecel[2];
    unsigned char brakeRaw[2], handBrakeRaw;
    unsigned char brakePad;
    TireCurveSpec steerCurve;
    TireCurveSpec tireCurve[2];
    unsigned char driveFlags;
    unsigned char downforceScaleRaw[2];
    unsigned char brakeRateRaw, brakeThresholdRaw;
    unsigned char tractionSlipSlopeRaw, tractionSlipThresholdRaw, tractionGainRaw;
    unsigned char brakeCutScaleRaw;
    unsigned char downforceOffsetRaw[2];
    unsigned char throttleRateRaw, throttleThresholdRaw, throttleCutScaleRaw;
    unsigned char tractionGripScaleRaw;
    unsigned char driveTail[2];
    unsigned char tireWidthStep[2];
    unsigned char rimInches[2];
    unsigned char tireAspectStep[2];
    unsigned char aeroCount[2];
    unsigned char aeroAngle[2][4], aeroForce[2][4];
    unsigned char surfaceIndex[16];
    TireSurfaceSpec surfaces[6];

    void load(CarEquipments *car, int option, int mode, int flags, const char *caller);
    void decodeDiffTypes();
    void encodeDiffTypes();
    int applyAutoGearing(void *ctx);
    void configureTransmission(TransmissionParams *params, EngineParams *engine, void *ctx);
    void buildGearGraph(GearGraph *gears);
    int buildGraphs(GearGraph *gears, EngineGraph *graph, EngineCondition *condition);
    void tireDimensions(int axle, float *radius, float *width, float *sidewall);
    int driveType(unsigned char *type, unsigned char *axle, float *split, float *torque);
    void calculateRatios(int speed, short *out, int manual);
    void ratioLimits(int speed, int finalRatio, short *low, short *high);
    void configureBoost(EngineParams *engine, void *ctx);
};

struct EngineGraph {
    float peakPower;
    float peakTorque;
    unsigned short peakPowerRpm;
    unsigned short peakTorqueRpm;
    unsigned short revLimit;
    short count;
    short rpm[16];
    float power[16];
    float torque[16];
};

class EngineParams {
public:
    SplineTable curve;
    float rpmRad[16];
    float torqueNm[16];
    unsigned short revLimit;
    unsigned short idleRpm;
    float flywheelInertia;
    short boostRpm[2];
    unsigned char boostType[2];
    unsigned char boostPad;
    unsigned char hasPowerLimit;
    float maxPower;
    float powerLoss;
    float boost[2];
    float response[2];
    float boostFactor[2];
    float boostLimit;

    float torque(float speed, EngineCondition *condition);
    float angularMomentum(float speed);
    float limitTorque(float torque, float speed);
    float channelBoost(short rpm, int channel);
    float totalBoost(short rpmA, short rpmB, float *out);
    float limitedBoost(short rpmA, short rpmB, float *out);

    void buildGraph(EngineGraph *graph, EngineCondition *condition);
    void buildTorqueCurve(CarEngineSpec *spec, int powerBonus, void *ctx);
};

struct CurveSamples {
    unsigned char flags, count, negativeCount, positiveCount;
    unsigned char x[4], y[4];
};

struct ScaledCurve {
    float x[4], y[4];
    SplineTable table;
};

struct SpeedForceCurve {
    float coefficient, lowSpeed, highSpeed, lowValue, highValue, maximum;
    float sample(float speed) const {
        if (speed < 0.0f) speed = -speed;
        if (speed < lowSpeed) return lowValue;
        if (speed > highSpeed) return highValue;
        return lowValue + (speed - lowSpeed) * (highValue - lowValue) / (highSpeed - lowSpeed);
    }
};

struct SpeedForceTable {
    SpeedForceCurve axle[2];
    float narrow, wide;
    SpeedForceCurve wheel;
    float driveLow, driveHigh, driveLimit, speedGain, speedBase;
    float motionGain, levelGain, levelDecay, motionDecay, response;
};

#endif
