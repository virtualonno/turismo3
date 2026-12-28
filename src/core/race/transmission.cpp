#include "core/race/car_physics.h"

static const signed char diffCodes[8] = { 'f', 'r', 'n', 'm', 'h', 'v', 'y', 't' };

signed char decodeDiffType(signed char code) {
    signed char result = code;
    for (int i = 0; i < 8; ++i) {
        if (diffCodes[i] == code) {
            result = i;
            break;
        }
    }
    return result;
}

void CarEngineSpec::decodeDiffTypes() {
    for (unsigned int i = 0; i < 2; ++i) {
        diffCode[i] = decodeDiffType(diffCode[i]);
    }
}

void CarEngineSpec::encodeDiffTypes() {
    for (unsigned int i = 0; i < 2; ++i) {
        diffCode[i] = diffCode[i] < 8 ? diffCodes[diffCode[i]] : diffCode[i];
    }
}

int CarEngineSpec::applyAutoGearing(void *) {
    if (!autoGearing || !topSpeedTens) {
        return 0;
    }
    int speed;
    if (topSpeedTens == 255) {
        speed = 255;
    } else {
        speed = topSpeedTens * 10;
    }
    for (int i = 0; i < 8; ++i) {
        ratios[i] = -1;
    }
    calculateRatios(speed, ratios, 0);
    return 1;
}

void CarEngineSpec::configureTransmission(TransmissionParams *params, EngineParams *engine, void *ctx) {
    float inertia[2];
    float value;
    int i;

    driveType(&params->centerDiffType, &params->drivenAxle, &params->split, &params->lockingTorque);
    for (unsigned int axle = 0; axle < 2; ++axle) {
        params->diffType[axle] = decodeDiffType(diffCode[axle]);
    }
    switch (params->centerDiffType) {
    case 0:
        if (params->diffType[0]) {
            params->diffType[0] = 0;
        }
        if (!params->diffType[1]) {
            params->diffType[1] = 2;
        }
        break;
    case 1:
        if (!params->diffType[0]) {
            params->diffType[0] = 2;
        }
        if (params->diffType[1]) {
            params->diffType[1] = 0;
        }
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        if (!params->diffType[0]) {
            params->diffType[0] = 2;
        }
        if (!params->diffType[1]) {
            params->diffType[1] = 2;
        }
        break;
    }
    for (unsigned int axle = 0; axle < 2; ++axle) {
        switch (params->diffType[axle]) {
        case 0:
        case 1:
        case 2:
            params->diffInitial[axle] = 0.0f;
            params->diffAccel[axle] = 0.0f;
            params->diffDecel[axle] = 0.0f;
            break;
        case 3:
        case 4:
            params->diffInitial[axle] = diffInitial[axle] * 9.8f;
            params->diffAccel[axle] = diffAccel[axle] * 0.01f;
            params->diffDecel[axle] = diffDecel[axle] * 0.01f;
            break;
        case 5:
            params->diffInitial[axle] = (float)diffInitial[axle] * (float)diffInitial[axle];
            params->diffAccel[axle] = diffAccel[axle] * 0.1f * 9.8f;
            params->diffDecel[axle] = 0.0f;
            break;
        case 6:
            params->diffInitial[axle] = diffInitial[axle] * 9.8f;
            params->diffAccel[axle] = diffAccel[axle] * 0.01f;
            params->diffDecel[axle] = diffDecel[axle] * 0.01f;
            break;
        case 7:
            params->diffInitial[axle] = diffInitial[axle] * 0.01f;
            params->diffAccel[axle] = diffAccel[axle] * 0.01f;
            params->diffDecel[axle] = diffDecel[axle] * 0.01f;
            break;
        }
    }

    applyAutoGearing(ctx);
    params->gearCount = gearCount;
    int count = params->gearCount;
    // The passes over active and unused slots leave the ratio table untouched.
    for (i = 0; i <= count; ++i)
        ;
    for (i = 0; i <= params->gearCount; ++i) {
        params->gearRatios[i] = ratios[i] * 0.001f * (finalDrive * 0.001f);
    }
    params->gearRatios[0] = -params->gearRatios[0];
    for (i = params->gearCount + 1; i < 8; ++i)
        ;

    tireDimensions(0, &params->tireRadius[0], &params->tireWidth[0], &params->tireSidewall[0]);
    tireDimensions(1, &params->tireRadius[1], &params->tireWidth[1], &params->tireSidewall[1]);
    if (params->tireRadius[0] != 0.0f) {
        params->inverseRadius[0] = 1.0f / params->tireRadius[0];
    }
    if (params->tireRadius[1] != 0.0f) {
        params->inverseRadius[1] = 1.0f / params->tireRadius[1];
    }
    for (int axle = 0; axle < 2; ++axle) {
        inertia[axle] = wheelInertiaRaw[axle] * 0.01f;
    }
    for (int axle = 0; axle < 2; ++axle) {
        float moment = inertia[axle];
        if (moment != 0.0f) {
            params->wheelInertia[axle] = params->tireRadius[axle] / moment;
            value = params->inverseRadius[axle];
            moment *= value;
            moment *= value;
            params->wheelMoment[axle] = moment;
        }
    }
    params->flywheelInertia = flywheelInertiaRaw * 0.001f;
    if (flywheelInertiaRaw) {
        params->invFlywheelInertia = 1.0f / params->flywheelInertia;
    }
    for (int axle = 0; axle < 2; ++axle) {
        value = wheelMassRaw[axle];
        params->wheelMass[axle] = value * 0.01f * (finalDrive * 0.001f) + inertia[axle] * 2.0f;
    }
    params->invTotalWheelMass = 1.0f / (params->wheelMass[0] + params->wheelMass[1]);

    params->shiftMarginRpm = shiftMarginTens * 10;
    params->shiftRpm = shiftRpmHundreds * 100;
    params->weightForce = weightKg * 9.8f;
    for (i = 0; i <= params->gearCount; ++i) {
        params->ratios[i] = params->gearRatios[i] / params->tireRadius[params->drivenAxle];
    }
    if (params->shiftMarginRpm - 500 < engine->idleRpm) {
        params->shiftMarginRpm = engine->idleRpm + 500;
    }
    for (i = 1; i < params->gearCount; ++i) {
        // Engine speed after the upshift, less the rpm spanned by 10 km/h in the next gear.
        int rpm = (int)(params->shiftRpm * 0.10471976f * params->gearRatios[i + 1] / params->gearRatios[i] * 60.0f / 6.2831855f)
                - (int)(params->ratios[i + 1] * (10.0f / 3.6f) * 60.0f / 6.2831855f);
        int low = params->shiftMarginRpm + 500;
        if (rpm < low) {
            rpm = low;
        }
        params->downshiftRpm[i - 1] = rpm;
    }
}

void TransmissionParams::buildGraph(EngineParams *engine, GearGraph *out) {
    int count = gearCount;
    out->gearCount = count;
    for (int i = 0; i <= count; ++i) {
        int rpm = (i == 0 || i == 1) ? 1000 : downshiftRpm[i - 2];
        out->startRpm[i] = rpm;
        float speed = rpm * 0.104719758f;
        if (i == 0) {
            speed = -speed;
        }
        out->startSpeed[i] = speed / ratios[i];
        rpm = (i == 0 || i == count) ? engine->revLimit : shiftRpm;
        out->endRpm[i] = rpm;
        speed = rpm * 0.104719758f;
        if (i == 0) {
            speed = -speed;
        }
        out->endSpeed[i] = speed / ratios[i];
    }
}

void CarEngineSpec::buildGearGraph(GearGraph *gears) {
    TransmissionParams transmission;
    EngineParams engine;
    EngineCondition standard;
    engine.buildTorqueCurve(this, 0, 0);
    configureTransmission(&transmission, &engine, 0);
    transmission.buildGraph(&engine, gears);
}

int CarEngineSpec::buildGraphs(GearGraph *gears, EngineGraph *graph, EngineCondition *condition) {
    TransmissionParams transmission;
    EngineParams engine;
    EngineCondition standard;
    if (!condition) {
        condition = &standard;
    }
    engine.buildTorqueCurve(this, 0, 0);
    configureTransmission(&transmission, &engine, 0);
    engine.buildGraph(graph, condition);
    transmission.buildGraph(&engine, gears);
    return (int)graph->peakPower;
}
