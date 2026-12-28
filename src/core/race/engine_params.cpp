#include "core/race/car_physics.h"
#include "core/race/engine_params.h"

float EngineParams::torque(float speed, EngineCondition *condition) {
    EngineCondition standard;
    if (!condition) {
        condition = &standard;
    }
    float value = curve.evaluate(speed);
    return value * engineCorrection.factor(condition);
}

float EngineParams::angularMomentum(float speed) {
    return flywheelInertia * speed;
}

float EngineParams::limitTorque(float torque, float speed) {
    if (!hasPowerLimit) {
        return torque;
    }
    float power = torque * speed;
    if (power <= maxPower * (1.0f - powerLoss)) {
        return torque;
    }
    float limit = maxPower * (1.0f - powerLoss * 0.5f);
    if (!(power >= maxPower)) {
        float delta = maxPower - power;
        limit -= delta * delta / (2.0f * powerLoss * maxPower);
    }
    limit /= speed;
    return limit < torque ? limit : torque;
}

float EngineParams::channelBoost(short rpm, int channel) {
    float value = 0.0f;
    int peak = boostRpm[channel];
    if (rpm < peak) {
        switch (boostType[channel]) {
        case 0: {
            float delta = rpm - peak;
            value = boost[channel] - boostFactor[channel] * delta * delta;
            break;
        }
        case 1:
            value = boostFactor[channel] * rpm * rpm;
            break;
        case 2:
            value = boost[channel] * rpm / peak;
            break;
        }
    } else if (rpm < 3 * peak) {
        float delta = rpm - peak;
        value = boost[channel] - boostFactor[channel] * delta * delta * 0.25f;
    }
    return value;
}

float EngineParams::totalBoost(short rpmA, short rpmB, float *out) {
    short rpm[2];
    rpm[0] = rpmA;
    rpm[1] = rpmB;
    float total = 0.0f;
    out[0] = 0.0f;
    out[1] = 0.0f;
    for (int i = 0; i < 2; ++i) {
        if (boost[i] != 0.0f) {
            out[i] = channelBoost(rpm[i], i);
            total += out[i];
        }
    }
    return total + 1.0f;
}

float EngineParams::limitedBoost(short rpmA, short rpmB, float *out) {
    float total = totalBoost(rpmA, rpmB, out);
    float maximum = boostLimit + 1.0f;
    if (maximum < total) {
        total = maximum;
    }
    return total;
}

void CarEngineSpec::configureBoost(EngineParams *engine, void *ctx) {
    if (boostLimitTenths == 0) {
        engine->boostLimit = 0.0f;
    } else {
        engine->boostLimit = boostLimitTenths * 0.1f;
        if (!boostRpmHundreds[0] || !boostTenths[0] || !responseTenths[0]) {
            engine->boostLimit = 0.0f;
        }
    }
    if (engine->boostLimit == 0.0f) {
        engine->boostType[0] = 0;
        engine->boost[0] = 0.0f;
        engine->response[0] = 0.0f;
        engine->boostFactor[0] = 0.0f;
        engine->boostRpm[0] = 0;
        engine->boostType[1] = 0;
        engine->boost[1] = 0.0f;
        engine->response[1] = 0.0f;
        engine->boostFactor[1] = 0.0f;
        engine->boostRpm[1] = 0;
        return;
    }
    engine->boostType[0] = boostType[0];
    if (engine->boostType[0] >= 3) {
        engine->boostType[0] = 0;
    }
    engine->boost[0] = boostTenths[0] * 0.1f;
    engine->response[0] = responseTenths[0] * 0.1f;
    engine->boostRpm[0] = boostRpmHundreds[0] * 100;
    float first = engine->boostRpm[0];
    engine->boostFactor[0] = engine->boost[0] / (first * first);

    engine->boostType[1] = 0;
    engine->boost[1] = 0.0f;
    engine->response[1] = 0.0f;
    engine->boostRpm[1] = 0;
    engine->boostFactor[1] = 0.0f;
    if (boostTenths[1] + responseTenths[1] + boostRpmHundreds[1] == 0) {
        return;
    }
    if (!boostTenths[1] || !boostRpmHundreds[1] || !responseTenths[1]) {
        return;
    }
    engine->boostType[1] = boostType[1];
    if (engine->boostType[1] >= 3) {
        engine->boostType[1] = 0;
    }
    engine->boost[1] = boostTenths[1] * 0.1f;
    engine->response[1] = responseTenths[1] * 0.1f;
    engine->boostRpm[1] = boostRpmHundreds[1] * 100;
    float second = engine->boostRpm[1];
    engine->boostFactor[1] = engine->boost[1] / (second * second);
}

void EngineParams::buildTorqueCurve(CarEngineSpec *spec, int powerBonus, void *ctx) {
    int i;
    float channelValues[2];

    this->idleRpm = spec->idleRpmTens * 10;
    if (spec->redlineHundreds != 0) {
        this->revLimit = spec->redlineHundreds * 100;
    } else {
        this->revLimit = spec->rpmPoints[spec->numPoints - 1] * 100;
    }

    int minLimit = spec->shiftRpmHundreds * 100 + 200;
    if (this->revLimit < minLimit) {
        this->revLimit = minLimit;
    }

    if (spec->torqueRaw[spec->numPoints - 1] == 0) {
        spec->torqueRaw[spec->numPoints - 1] = spec->torqueRaw[spec->numPoints - 2];
    }

    int count = spec->numPoints;
    for (i = 0; i < count; i++) {
        this->rpmRad[i] = (float)(spec->rpmPoints[i] * 100) * 0.104719758f;
    }

    float startScale;
    if (spec->startScaleRaw == 0) {
        startScale = 1.0f;
    } else {
        startScale = (float)spec->startScaleRaw * 0.01f;
    }

    float endScale;
    if (spec->endScaleRaw == 0) {
        endScale = 1.0f;
    } else {
        endScale = (float)spec->endScaleRaw * 0.001f;
    }

    float rpmMin = this->rpmRad[0];
    float rpmMax = this->rpmRad[count - 1];

    float baseScale;
    if (spec->baseScaleRaw == 0) {
        baseScale = 1.0f;
    } else {
        baseScale = (float)spec->baseScaleRaw * 0.001f;
    }
    baseScale *= 0.01f;

    for (i = 0; i < count; i++) {
        float scale = baseScale * (startScale + (endScale - startScale) * (this->rpmRad[i] - rpmMin) / (rpmMax - rpmMin));
        int raw = spec->torqueRaw[i];
        if (raw < -1) {
            raw += 0x10000;
        }
        this->torqueNm[i] = (float)raw * 9.8f * scale;
    }

    curve.initialize(spec->numPoints, this->rpmRad, this->torqueNm, 0, 0);

    this->flywheelInertia = (float)spec->flywheelRaw * 0.1f * 9.8f / this->rpmRad[spec->numPoints - 1];
    spec->configureBoost(this, ctx);

    for (i = 0; i < this->curve.count; i++) {
        int rpm = spec->rpmPoints[i] * 100;
        float p1 = limitedBoost(rpm, rpm, channelValues);
        float p2 = totalBoost(rpm, rpm, channelValues);
        this->torqueNm[i] *= p1 / p2;
    }

    this->hasPowerLimit = 0;
    this->maxPower = 0.0f;
    if (powerBonus > 0) {
        this->hasPowerLimit = 1;
        float power = (float)powerBonus * 9.8f * 716.2f * 6.28318548f / 60.0f;
        float loss = (float)defaultCarOptions.powerLossCoeff * 0.01f;
        this->powerLoss = loss;
        this->maxPower = power / (1.0f - loss * 0.5f);
    }
}

void EngineParams::buildGraph(EngineGraph *graph, EngineCondition *condition) {
    float peakPower = 0.0f;
    int peakPowerRpm = 0;
    float peakTorque = 0.0f;
    int peakTorqueRpm = 0;
    int rpm;
    int count = 0;
    for (int i = 0; i < curve.count; ++i) {
        rpm = (int)(rpmRad[i] * 60.0f / 6.28318548f);
        rpm = (rpm + 50) / 100 * 100;
        if (count <= 0 || graph->rpm[count - 1] < rpm) {
            graph->rpm[count++] = rpm;
        }
    }
    graph->count = count;
    int last = graph->revLimit = revLimit;
    if (last < graph->rpm[count - 1]) {
        last = graph->rpm[count - 1];
    }
    int index = 0;
    for (rpm = graph->rpm[0]; rpm <= last; rpm += 100) {
        float speed = rpm * 0.104719758f;
        float value = limitTorque(torque(speed, condition), speed) / 9.8f;
        float power = value * rpm / 716.2f;
        if (graph->rpm[index] == rpm) {
            graph->power[index] = power;
            graph->torque[index] = value;
            ++index;
        }
        if (rpm <= graph->revLimit) {
            if (peakTorque < value) {
                peakTorque = value;
                peakTorqueRpm = rpm;
            }
            if (peakPower < power) {
                peakPower = power;
                peakPowerRpm = rpm;
            }
        }
    }
    if (graph) {
        graph->peakPower = peakPower;
        graph->peakPowerRpm = peakPowerRpm;
        graph->peakTorque = peakTorque;
        graph->peakTorqueRpm = peakTorqueRpm;
    }
}
