#ifndef CORE_RACE_CONTROL_TUNING_H
#define CORE_RACE_CONTROL_TUNING_H

struct RaceControlConfig {
    unsigned char rampFrames[6];
    unsigned char rampDeadzoneRaw;
    unsigned char pad07[5];
    unsigned char threshold0Raw;
    unsigned char threshold1Raw;
    unsigned char threshold2Raw;
    unsigned char rangeMinRaw[2];
    unsigned char rangeMidRaw;
    unsigned char rangeMaxRaw;
    unsigned char pad13;
    unsigned char manualOverride;
    unsigned char partThrottleDrop;
    unsigned char liftDownshift;
    unsigned char brakeDownshift;
    unsigned char pad18[11];
    unsigned char steerLimitRaw[3];
    unsigned char pad26[6];
    unsigned char steerCurve0Mode;
    unsigned char steerCurve0Param;
    unsigned char pad2e[2];
    unsigned char steerCurve1Mode;
    unsigned char steerCurve1Param;
    unsigned char pad32[2];
    unsigned char tableScale0Raw;
    unsigned char tableCurveMode;
    unsigned char tableCurveParam;
    unsigned char scaleBySpeed;
    unsigned char tableScale1Raw;
    unsigned char forceFilter;
    unsigned char tableScale2Raw;
    unsigned char tableRatio0Raw;
    unsigned char tableAngle0Raw;
    unsigned char tableRatio1Raw;
    unsigned char tableAngle1Raw;
    unsigned char reserved[9];
};

extern RaceControlConfig raceControlConfig;

#endif
