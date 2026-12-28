#include <new>
#include "core/graphics/ee_math.h"
#include "core/race/dynamics_conductor.h"
#include "core/system/unit_arena_64.h"
#include <string.h>

struct DamperTable;

extern "C" int courseLineMode(int mode, int type);
float sceneAtan2(float y, float x);
float raceCosine(float angle);
float peakSlipAngle(TireSurfaceParams *tire);
float wheelAngularSpeedForVelocity(unsigned int car, unsigned int wheel, float speed);

extern SplineTable airDragTable;
extern float airDensity[16];
extern float draftRange;

void initializeSteeringTable(SplineTable *table, float *speed, float *angle, unsigned char count,
                             const unsigned char *kmh, const unsigned char *degrees) {
    for (int i = 0; i < count; ++i) {
        speed[i] = kmh[i] * 0.2777778f;
        angle[i] = degrees[i] * 0.2f * 0.017453292f;
    }
    table->initialize(count, speed, angle, 0, 0);
}

void CarParamsSub::estimateTopSpeed(EngineCondition *condition) {
    TransmissionParams *trans = &transmission;
    int limitKmh = (int)(topSpeed * 3.6f);
    int step = limitKmh / 500 + 1;
    int gear = 1;
    for (int kmh = 0; kmh < limitKmh; kmh += step) {
        EngineParams *eng = &engine;
        float speed = (float)kmh * 0.2777778f;
        float engineSpeed = speed * trans->ratios[gear];
        float speedSq = speed * speed;
        int rpm = (int)(engineSpeed * 60.0f / 6.2831855f);
        float drive = eng->limitTorque(eng->torque(engineSpeed, condition), engineSpeed) * trans->ratios[gear];
        float d0 = downforceDrag[0] * speedSq;
        float d1 = downforceDrag[1] * speedSq;
        float drag = airDragTable.evaluateLinear(speed) * airDensity[0] *
                         (dragBase + d0 + d1) +
                     dragCoeff * speedSq;
        if (drive > drag) {
            topSpeed = speed;
        }
        if (gear < trans->gearCount && rpm > trans->shiftRpm) {
            ++gear;
        }
    }
}

void CarParamsSub::initTopSpeed(EngineCondition *condition, void *) {
    float maxSpeed = (float)engine.revLimit * 0.10471976f / transmission.ratios[transmission.gearCount];
    float area = brakeTorque[0] * transmission.inverseRadius[0] * 2.0f * 2.0f;
    topSpeed = maxSpeed;
    aeroScale = mass / area;
    estimateTopSpeed(condition);
}

float inversePercent(unsigned char value) {
    return 100.0f / value;
}

void decodeDamper(float *x, float *y, float *u, float *v, unsigned char a,
                  unsigned char b, unsigned char c, unsigned char d, float scale) {
    *x = a * 0.01f;
    *y = b * 5.0f * 9.8f;
    *u = c * 0.01f;
    *v = d * 5.0f * 9.8f;
    *x *= scale;
    *u *= scale;
}

void fitDamperCurve(float *outA, float *outB, float *outC, DamperTable *, const char *,
                    float x0, float y0, float x1, float y1) {
    *outA = *outB = *outC = 0.0f;
    if (y0 == 0.0f) {
        return;
    }
    if (y1 == 0.0f) {
        return;
    }
    if (x0 == 0.0f) {
        return;
    }
    if (x1 == 0.0f) {
        return;
    }
    if (x1 <= x0) {
        return;
    }
    if (y1 <= y0) {
        return;
    }
    float det = y0 * x1 - y1 * x0;
    if (det <= 0.0f) {
        return;
    }
    float num = y0 * y0 * x1 - y1 * y1 * x0;
    if (num > 0.0f) {
        return;
    }
    float mid = num / (det + det);
    float q = (y0 * y1 * (y1 - y0)) / det;
    *outC = EeMath::sqrt(q);
    float p = -(mid * mid) / q;
    *outA = p;
    *outB = -(*outC) * EeMath::sqrt(-p);
}

void initSuspensionAxle(SuspensionParams *axle, const unsigned char *spec,
                        unsigned char ratePercent, DamperTable *table) {
    float rawRate = (float)spec[0] * 980.0f;
    float scale = (float)ratePercent * 0.01f;
    axle->springRate = rawRate * scale;
    float damperScale = inversePercent(ratePercent);

    float d0, d1, d2, d3;
    decodeDamper(&d0, &d1, &d2, &d3,
                 spec[4], spec[5], spec[6], spec[7], damperScale);
    fitDamperCurve(&axle->compression[0], &axle->compression[1], &axle->compression[2],
                   table, "Front/Bound", d0, d1, d2, d3);

    decodeDamper(&d0, &d1, &d2, &d3,
                 spec[8], spec[9], spec[10], spec[11], damperScale);
    fitDamperCurve(&axle->rebound[0], &axle->rebound[1], &axle->rebound[2],
                   table, "Front/Rebound", d0, d1, d2, d3);

    axle->antiRoll = (float)spec[1] * 10.0f * 9.8f;
    axle->bumpRate = (float)spec[2] * 10000.0f * 9.8f;
    axle->unsprungMass = (float)spec[3] * 0.25f;
    axle->preload = (float)spec[3] * 0.25f * 9.8f;
    axle->bumpDamping = (float)spec[13] * 10.0f * 9.8f;
}

void initSuspensionHeights(CarParamsSub *params, SuspensionParams *axle,
                           const CarEngineSpec *spec, int axleIndex, void *) {
    if (axle->springRate != 0.0f) {
        axle->referenceHeight = (-params->axleWeight[axleIndex] * 0.5f) / axle->springRate;
    }

    axle->restHeight = params->transmission.tireRadius[axleIndex] - params->wheelOffset[axleIndex] + axle->referenceHeight;

    float maxTravel = (float)spec->height[axleIndex] * 0.001f;
    float base = axle->referenceHeight - params->wheelOffset[axleIndex];
    if (params->wheelOffset[axleIndex] < maxTravel) {
        maxTravel = params->wheelOffset[axleIndex];
    }
    axle->lowerLimit = base + maxTravel;

    float droop = (float)((const unsigned char *)spec + (axleIndex << 4))[70] * 0.001f;
    if (droop + maxTravel > params->wheelOffset[axleIndex]) {
        axle->bumpStop = axle->lowerLimit;
    } else {
        axle->bumpStop = (base + params->wheelOffset[axleIndex]) - droop;
    }

    float minStop = axle->referenceHeight + (float)spec->bumpHeightMm[axleIndex] * 0.001f;
    float stop = axle->preload / axle->springRate;
    axle->upperLimit = minStop;
    if (stop < minStop) {
        axle->upperLimit = stop;
    }
}

TireSurfaceParams *CarParamsSub::tireSurface(int wheel, int surface) {
    return &tireSurfaces[surfaceIndex[wheel >> 1][surface]];
}

struct TireGripData {
    unsigned char slipHeader[19];
    unsigned char negCount;
    unsigned char negX[6];
    unsigned char negResistance[6];
    unsigned char negGrip[6];
    unsigned char posCount;
    unsigned char posX[6];
    unsigned char posResistance[6];
    unsigned char posGrip[6];
};

struct TireSlipData {
    unsigned char basePercent;
    unsigned char maxAngleDeg;
    unsigned char lateralCount;
    unsigned char lateralX[8];
    unsigned char lateralY[8];
    unsigned char gripAndSurfaceData[94 - 19];
    unsigned char longitudinalCount;
    unsigned char longitudinalX[6];
    unsigned char longitudinalY[6];
};

struct TireSurfaceData {
    unsigned char basePercent;
    unsigned char slipAndGripData[57 - 1];
    unsigned char loadCount;
    unsigned char loadX[4];
    unsigned char loadY[4];
    unsigned char loadTail[75 - 66];
    unsigned char surfacePct[16];
    unsigned char longitudinalData[107 - 91];
    unsigned char wearRatePercent;
};

struct TireSurfaceLayout {
    float baseGrip;
    float wearRate;
    float surfaceScale[16];
    SplineTable lateral;
    float latX[8];
    float latY[8];
    float peakSlip;
    SplineTable longitudinalCurve;
    float longitudinalX[6];
    float longitudinalY[6];
    SplineTable resistanceCurve;
    float gripX[12];
    float resistanceY[12];
    float peakNegX;
    float peakPosX;
    float peakPosY;
    SplineTable gripCurve;
    float gripY[12];
    SplineTable loadCurve;
    float loadX[4];
    float loadY[4];
};

void initTireGripCurve(TireSurfaceLayout *tire, TireGripData *data) {
    data->negX[0] = 0;
    data->negGrip[0] = data->posGrip[0];
    data->negResistance[0] = 0;
    data->posX[0] = 0;
    data->posResistance[0] = 0;

    int negCount = data->negCount;
    int posCount = data->posCount;
    float maxY = 0.0f;
    tire->peakNegX = 0.0f;

    int i;
    for (i = 0; i < negCount; ++i) {
        int dst = negCount - 1 - i;
        tire->gripX[dst] = -(float)data->negX[i] / 255.0f;
        tire->resistanceY[dst] = (float)data->negResistance[i] / 200.0f;
        float y = tire->resistanceY[dst];
        if (y > maxY) {
            maxY = y;
            tire->peakNegX = tire->gripX[dst];
        }
        tire->gripY[dst] = (float)data->negGrip[i] / 200.0f;
    }

    maxY = 0.0f;
    tire->peakPosX = 0.0f;
    tire->peakPosY = 1.0f;

    for (i = 0; i < posCount; ++i) {
        int j = i - 1;
        int dst = negCount + j;
        tire->gripX[dst] = (float)data->posX[i] / 255.0f;
        float y = (float)data->posResistance[i] / 200.0f;
        tire->resistanceY[dst] = y;
        if (y > maxY) {
            tire->peakPosX = tire->gripX[dst];
            maxY = y;
            tire->peakPosY = y;
        }
        tire->gripY[dst] = (float)data->posGrip[i] / 200.0f;
    }

    tire->resistanceCurve.initialize(negCount + posCount - 1, tire->gripX, tire->resistanceY, 0, 0);
    tire->gripCurve.initialize(negCount + posCount - 1, tire->gripX, tire->gripY, 0, 0);
}

void initTireSlipCurves(TireSurfaceLayout *tire, TireSlipData *data) {
    int deg = data->maxAngleDeg;
    if (deg == 0) {
        deg = 90;
    }
    data->lateralX[0] = 0;
    data->lateralY[0] = 0;
    float maxAngle = (float)deg * 0.017453292f;
    if (maxAngle > 1.5707964f) {
        maxAngle = 1.5707964f;
    }

    int count = data->lateralCount;
    int i;
    for (i = 0; i < count; ++i) {
        tire->latX[i] = (float)data->lateralX[i] * maxAngle / 255.0f;
        tire->latY[i] = (float)data->lateralY[i] / 200.0f;
    }
    tire->lateral.initialize(count, tire->latX, tire->latY, 0, 0);

    count = data->longitudinalCount;
    data->longitudinalX[0] = 0;
    data->longitudinalY[0] = 0;
    maxAngle = 1.5707964f;
    for (i = 0; i < count; ++i) {
        tire->longitudinalX[i] = (float)data->longitudinalX[i] * maxAngle / 255.0f;
        tire->longitudinalY[i] = (float)data->longitudinalY[i] / 200.0f;
    }
    tire->longitudinalCurve.initialize(count, tire->longitudinalX, tire->longitudinalY, 0, 0);
}

void initTireSurfaceScale(CarParamsSub *, TireSurfaceLayout *tire, TireSurfaceData *data, float scale) {
    int count = data->basePercent;
    if (count == 0) {
        count = 100;
    }
    float base = (float)count * 0.01f;
    float ratio = scale / base;

    int i;
    for (i = 0; i < 16; ++i) {
        int pct = data->surfacePct[i];
        if (pct == 0) {
            tire->surfaceScale[i] = base;
        } else {
            tire->surfaceScale[i] = (float)pct * 0.01f * base;
        }
    }

    tire->wearRate = (float)data->wearRatePercent * 0.01f;
    tire->surfaceScale[11] = ratio;
    if (ratio > 1.0f) {
        tire->surfaceScale[11] = 1.0f;
    }

    count = data->loadCount;
    data->loadX[0] = 0;
    for (i = 0; i < count; ++i) {
        tire->loadX[i] = (float)data->loadX[i] * 20.0f * 9.8f;
        tire->loadY[i] = (float)data->loadY[i] / 200.0f;
    }
    tire->loadCurve.initialize(count, tire->loadX, tire->loadY, 0, 0);
    tire->baseGrip = tire->gripCurve.evaluate(0.0f) * 9.8f;
}

int CarParamsSub::configure(CarEngineSpec *spec, int option, void *ctx, RaceLimits *limits,
                            EngineCondition *condition) {
    unsigned int n;

    hasAero = spec->hasAero;
    if (spec->driveLayout > 4) {
        spec->driveLayout = 0;
    }

    float front = spec->frontWeightPercent * 0.01f;
    axlePos[0] = spec->frontAxleMm * 0.001f;
    axlePos[1] = spec->rearAxleMm * 0.001f;
    wheelbase = spec->axleBaseMm * 0.001f;
    frontWeight = front;
    axleDistance[1] = wheelbase * front;
    axleDistance[0] = wheelbase - axleDistance[1];
    rearWeight = 1.0 - front;
    centerOfMassOffset = -(axleDistance[0] - axleDistance[1]) * 0.5f;
    axlePos[0] -= centerOfMassOffset;
    axlePos[1] += centerOfMassOffset;
    bodyWidth = spec->bodyWidthMm * 0.001f;
    halfTrack[0] = (spec->trackMm[0] - spec->wheelOffset[0] * 2) * 0.001f * 0.5f;
    halfTrack[1] = (spec->trackMm[1] - spec->wheelOffset[1] * 2) * 0.001f * 0.5f;
    trackWidth = (halfTrack[0] * front + halfTrack[1] * (1.0 - front)) * 2.0;
    bodyHeight = spec->bodyHeightMm * 0.001f;

    engine.buildTorqueCurve(spec, limits->powerBonusStep * 10, ctx);
    spec->configureTransmission(&transmission, &engine, ctx);
    courseLineType = courseLineMode(spec->driveLayout, spec->centerDiff);

    signed char used[6];
    memset(used, 0, sizeof(used));
    for (n = 0; n < 16; ++n) {
        unsigned char surface = spec->surfaceIndex[n];
        if (surface > 2) {
            surface = 0;
        }
        surfaceIndex[0][n] = surface;
        surfaceIndex[1][n] = surface + 3;
        ++used[surface];
        ++used[surface + 3];
    }

    for (n = 0; n < 6; ++n) {
        if (!used[n]) {
            continue;
        }
        unsigned int source = spec->enabled ? n : n % 3;
        TireSurfaceParams *tire = &tireSurfaces[n];
        TireSurfaceSpec *surface = &spec->surfaces[source];
        initTireGripCurve((TireSurfaceLayout *)tire, (TireGripData *)surface);
        initTireSlipCurves((TireSurfaceLayout *)tire, (TireSlipData *)surface);
        tire->lateralY[8] = peakSlipAngle(tire);
        if (tire->lateralY[8] > 0.7853982f) {
            tire->lateralY[8] = 0.7853982f;
        }
        initTireSurfaceScale((CarParamsSub *)ctx, (TireSurfaceLayout *)tire, (TireSurfaceData *)surface,
                             defaultCarOptions.tireScale[source % 3] * 0.01f);
        unsigned int axle = n / 3;
        float load = wheelAngularSpeedForVelocity((unsigned int)this, axle * 2, axleWeight[axle] * 0.5f + suspension[axle].preload);
        tire->loadGrip *= tire->lastCurve.evaluateLinear(load);
    }

    for (int i = 0; i < 2; ++i) {
        int count = spec->aeroCount[i];
        for (int j = 0; j < count; ++j) {
            float angle = (128 - spec->aeroAngle[i][j]) * 0.06981317f / 32.0f;
            float force = spec->aeroForce[i][j] / 200.0f;
            int next = j + 1;
            aeroX[i][count - next] = angle;
            aeroY[i][count - j - 1] = force;
        }
        aeroTables[i].initialize(count, aeroX[i], aeroY[i], 0, 0);
    }

    for (int i = 0; i < 2; ++i) {
        float low = defaultCarOptions.suspBias0 * 98.0f;
        float range = defaultCarOptions.suspBias1 * 98.0f - low;
        suspBias[i] = low - range;
        float width = transmission.tireWidth[i];
        suspScale[i] = range / (width * 9800.0f);
    }

    // Tire grip in thousandths over 0.9, optionally scaled by the race's percent.
    int grip[2];
    grip[0] = spec->tireGripRaw[0];
    grip[1] = spec->tireGripRaw[1];
    int i;
    for (i = 0; i < 2; ++i) {
        rideHeight[i] = (grip[i] + 900) * 0.001f;
    }
    if (option == 2) {
        grip[0] = limits->tireGrip[0][courseLineType];
        grip[1] = limits->tireGrip[1][courseLineType];
        for (i = 0; i < 2; ++i) {
            if (grip[i] == 0) {
                grip[i] = 100;
            }
            rideHeight[i] *= grip[i] * 0.01f;
        }
    }

    float area = 0.0f;
    if (spec->dragAreaRaw == 0) {
        area = bodyWidth * bodyHeight * draftRange * 0.5f;
    } else {
        area = spec->dragAreaRaw / 10000.0f;
        area *= draftRange * 0.5f;
    }
    speedForceScale = spec->dragPercent * 0.01f;
    dragCoeff = area * speedForceScale;
    downforceDrag[0] = area * (spec->liftPercent[0] * 0.01f);
    downforceDrag[1] = area * (spec->liftPercent[1] * 0.01f);
    dragCoeff += (downforceDrag[0] + downforceDrag[1]) * 0.1f;

    for (int i = 0; i < 2; ++i) {
        int brake = spec->brakeRaw[i];
        brakeTorque[i] = brake * 10 * 9.8f;
        if (brake == 0) {
            downforceRatio[i] = 0.0f;
        } else {
            downforceRatio[i] = transmission.tireRadius[i] / brakeTorque[i];
        }
    }
    handBrakeTorque = spec->handBrakeRaw * 10 * 9.8f;
    for (int i = 0; i < 2; ++i) {
        downforceScale[i] = spec->downforceScaleRaw[i] * 0.1f;
        downforceOffset[i] = spec->downforceOffsetRaw[i] * 0.01f;
    }

    DriveForceParams *drive = &driveForces;
    unsigned char bits = spec->driveFlags;
    drive->brakeRate = spec->brakeRateRaw * 0.01f;
    drive->brakeThreshold = spec->brakeThresholdRaw * 0.01f;
    drive->brakeCutScale = spec->brakeCutScaleRaw * 0.01f;
    if (bits & 1) {
        drive->flags[0] = 1;
    } else {
        drive->flags[0] = 0;
    }
    drive->flags[1] = (bits >> 1) & 1;
    drive->flags[2] = (bits >> 2) & 1;
    drive->flags[3] = (bits >> 3) & 1;
    unsigned int m0 = *(unsigned int *)drive->flags;
    drive->oversteerBrakeActive = ((m0 & 0xffff) != 0 && drive->brakeRate != 0.0f);
    drive->oversteerCutActive = ((m0 & 0xffff0000) != 0 && drive->brakeCutScale != 0.0f);

    drive->throttleRate = spec->throttleRateRaw * 0.01f;
    drive->throttleThreshold = spec->throttleThresholdRaw * 0.01f;
    drive->throttleCutScale = spec->throttleCutScaleRaw * 0.01f;
    drive->understeerFlags[0] = (bits >> 4) & 1;
    drive->understeerFlags[1] = (bits >> 5) & 1;
    drive->understeerFlags[2] = (bits >> 6) & 1;
    drive->understeerFlags[3] = (bits >> 7) & 1;
    unsigned int m1 = *(unsigned int *)drive->understeerFlags;
    drive->understeerBrakeActive = ((m1 & 0xffff) != 0 && drive->throttleRate != 0.0f);
    drive->understeerCutActive = ((m1 & 0xffff0000) != 0 && drive->throttleCutScale != 0.0f);

    drive->tractionSlipSlope = spec->tractionSlipSlopeRaw * 0.1f;
    drive->tractionSlipThreshold = spec->tractionSlipThresholdRaw * 0.01f;
    drive->tractionGain = spec->tractionGainRaw * 0.1f;
    if (spec->tractionGripScaleRaw == 100 || spec->tractionGripScaleRaw == 0) {
        drive->tractionGripScale = 1.0f;
    } else {
        drive->tractionGripScale = spec->tractionGripScaleRaw * 0.01f;
    }

    maxSteerRad = spec->maxSteerDeg * 0.017453292f;
    initializeSteeringTable(&steerCurves[0].table, steerCurves[0].x, steerCurves[0].y,
                            spec->steerCurve.count, spec->steerCurve.x, spec->steerCurve.y);
    initializeSteeringTable(&steerCurves[1].table, steerCurves[1].x, steerCurves[1].y,
                            spec->tireCurve[1].count, spec->tireCurve[1].x, spec->tireCurve[1].y);
    initializeSteeringTable(&steerCurves[2].table, steerCurves[2].x, steerCurves[2].y,
                            spec->tireCurve[0].count, spec->tireCurve[0].x, spec->tireCurve[0].y);
    float base = wheelbase;
    float half = halfTrack[0];
    steerRatio[0] = sceneAtan2(base, base - half) / 0.7853982f;
    steerRatio[1] = sceneAtan2(base, base + half) / 0.7853982f;
    if (spec->casterAngle == 0) {
        casterFactor = 0.0f;
    } else {
        casterFactor = raceCosine(spec->casterAngle * 0.017453292f);
    }

    for (int i = 0; i < 2; ++i) {
        toe[i] = sceneAtan2((spec->toeRaw[i] - 128) * 0.5f * 0.001f, transmission.tireRadius[i]);
        camber[i] = -(spec->camberRaw[i] * 0.1f * 0.017453292f);
        int angle = spec->toe[i];
        camberGain[i] = angle * 0.017453292f;
        camberCurve[i] = aeroTables[i].evaluate(camber[i]);
        armLength[i] = spec->camber[i] * 0.01f;
    }

    float yaw = 0.0f;
    if (spec->yawInertiaHundreds == 0) {
        yaw = 6000.0f;
    } else {
        yaw = spec->yawInertiaHundreds * 100.0f;
    }
    yawInertia = yaw;
    invYawInertia = 1.0f / yaw;

    float pitch = 0.0f;
    if (spec->pitchInertiaHundreds == 0) {
        pitch = 4000.0f;
    } else {
        pitch = spec->pitchInertiaHundreds * 100.0f;
    }
    pitchInertia[0] = axleDistance[0] * 6.2831855f / pitch;
    pitchInertia[1] = axleDistance[1] * 6.2831855f / pitch;

    float roll = 0.0f;
    if (spec->rollInertiaHundreds == 0) {
        roll = 2000.0f;
    } else {
        roll = spec->rollInertiaHundreds * 100.0f;
    }
    rollInertia[0] = halfTrack[0] * 6.2831855f / roll;
    rollInertia[1] = halfTrack[1] * 6.2831855f / roll;

    initSuspensionAxle(&suspension[0], spec->dampers[0], spec->springPercent[0], (DamperTable *)ctx);
    initSuspensionAxle(&suspension[1], spec->dampers[1], spec->springPercent[1], (DamperTable *)ctx);

    // Both axles take the front limit.
    wheelOffset[0] = spec->heightLimit[0] * 0.001f;
    wheelOffset[1] = spec->heightLimit[0] * 0.001f;
    bodyRestHeight = wheelOffset[0] * frontWeight + wheelOffset[1] * rearWeight;
    float height = (spec->gravityHeightRaw * 0.001f + bodyRestHeight) * 0.5f;
    lateralTransfer = height / trackWidth;
    longitudinalTransfer = height / wheelbase;

    if (spec->massKg != 0) {
        mass = spec->massKg;
        float unsprung = suspension[0].unsprungMass + suspension[1].unsprungMass;
        mass += defaultCarOptions.massAdd0 + defaultCarOptions.massAdd1;
        float sprung = mass - unsprung * 2.0f;
        invMass = 1.0f / mass;
        dragBase = mass * 9.8f;
        if (sprung <= 0.0f) {
            sprung = 0.0f;
        } else {
            invSprungMass = 1.0f / sprung;
            axleWeight[0] = sprung * 9.8f * frontWeight;
            axleWeight[1] = sprung * 9.8f * rearWeight;
            longitudinalTransfer = sprung / mass * longitudinalTransfer;
            lateralTransfer = sprung * lateralTransfer;
        }
    }

    float scale = defaultCarOptions.axleScaleRaw * 0.01f * 6.2831855f;
    axleScale[0] = scale / (pitch + mass * axleDistance[0] * axleDistance[0]);
    axleScale[1] = scale / (pitch + mass * axleDistance[1] * axleDistance[1]);

    for (int i = 0; i < 2; ++i) {
        initSuspensionHeights(this, &suspension[i], spec, i, ctx);
    }
    initTopSpeed(condition, ctx);
    return 0;
}
