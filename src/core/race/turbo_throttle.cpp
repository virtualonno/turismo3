#include "core/race/car_physics.h"

float CarPhysics::throttleTorque(float throttle) {
    CarStateSub *s = &state;
    EngineParams *engine = &params.engine;
    float torque = 0.0f;
    switch (s->revCut) {
    case 0:
        if (s->engineRpm >= engine->revLimit) {
            s->revCut = 1;
        }
        break;
    default:
        if (s->engineRpm < engine->revLimit - 500) {
            s->revCut = 0;
        }
        break;
    }
    if (!s->revCut) {
        torque = throttle * (s->driveTorque + s->dragTorque);
    }
    return engine->limitTorque(torque - s->dragTorque, s->engineSpeed);
}

float updateTurboThrottle(CarPhysics *car, float throttle) {
    EngineParams *engine = &car->params.engine;
    CarStateSub *state = &car->state;
    float dt = car->distanceScale;

    float effThrottle = throttle;
    if (engine->boostLimit == 0.0f) {
        state->turboThrottle = throttle;
        state->turboWhineLevel = 0;
        state->prevTurboThrottle = throttle;
    } else {
        float dummy;
        float prevBoost = engine->limitedBoost(state->engineRpm, state->engineRpm, &dummy);
        state->prevTurboThrottle = state->turboThrottle;
        float targetRpm = state->turboThrottle * (float)state->engineRpm / prevBoost;
        short *turboRpm = &state->turboRpmPrimary;
        for (int i = 0; i < 2; ++i) {
            if (engine->boost[i] != 0.0f) {
                turboRpm[i] += (int)((targetRpm - (float)turboRpm[i]) * engine->response[i] * dt);
                if (turboRpm[i] < 0) {
                    turboRpm[i] = 0;
                }
            }
        }
        float curBoost = engine->limitedBoost(state->turboRpmPrimary, state->turboRpmSecondary, &dummy);
        float out = throttle * curBoost;
        float scale = 0.5f - (float)state->engineRpm * 0.000244140625f * 0.25f;
        if (scale < 0.0625f) {
            scale = 0.0625f;
        }
        state->blowoffLevel = 0.0f;
        float filtered = (state->boostGauge + (out + (1.0f - throttle) * scale)) * 0.5f;
        state->boostGauge = filtered;
        switch (state->blowoffActive) {
        case 0:
            if (throttle < 0.75f) {
                float delta = state->turboThrottle - 0.8f;
                if (delta < state->blowoffLevel) {
                    delta = state->blowoffLevel;
                }
                state->blowoffActive = 1;
                state->blowoffLevel = delta * 0.00390625f;
            }
            break;
        case 1:
            if (throttle > 0.9f) {
                state->blowoffActive = 0;
            }
            break;
        }
        state->turboThrottle = out;
        if (out >= prevBoost) {
            effThrottle = 1.0f;
        } else {
            effThrottle = out / prevBoost;
        }
        state->peakTurboRpm = state->turboRpmPrimary;
        if ((unsigned short)state->peakTurboRpm < state->turboRpmSecondary) {
            state->peakTurboRpm = state->turboRpmSecondary;
        }
    }

    float torque = car->throttleTorque(effThrottle);
    if (engine->boostLimit > 0.0f) {
        float over = state->prevTurboThrottle - 0.75f;
        if (over <= 0.0f) {
            state->turboWhineLevel = 1;
        } else if (torque <= 0.0f) {
            state->turboWhineLevel = 1;
        } else {
            float v;
            if (torque >= 588.0f) {
                v = over;
            } else {
                v = over * torque * 0.0017006802f;
            }
            int level = (int)(v * v * 128.0f);
            if (level >= 128) {
                level = 127;
            }
            if (level <= 0) {
                level = 1;
            }
            state->turboWhineLevel = (unsigned char)level;
        }
    }
    return torque;
}
