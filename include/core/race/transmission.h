#ifndef CORE_RACE_TRANSMISSION_H
#define CORE_RACE_TRANSMISSION_H

class EngineParams;

struct GearGraph {
    int gearCount;
    unsigned short startRpm[8];
    unsigned short endRpm[8];
    float startSpeed[8];
    float endSpeed[8];
};

struct TransmissionParams {
    unsigned char centerDiffType;
    unsigned char centerDiffPad;
    unsigned char gearCount;
    unsigned char drivenAxle;
    float split;
    float lockingTorque;
    float flywheelInertia;
    unsigned char diffType[2];
    unsigned char diffTypePad[2];
    float diffInitial[2];
    float diffAccel[2];
    float diffDecel[2];
    unsigned short shiftMarginRpm;
    unsigned short shiftRpm;
    unsigned short downshiftRpm[6];
    float gearRatios[8];
    float ratios[8];
    float tireRadius[2];
    float inverseRadius[2];
    float tireWidth[2];
    float tireSidewall[2];
    float weightForce;
    float wheelInertia[2];
    float wheelMass[2];
    float invTotalWheelMass;
    float invFlywheelInertia;
    float wheelMoment[2];

    void buildGraph(EngineParams *engine, GearGraph *out);
};

#endif
