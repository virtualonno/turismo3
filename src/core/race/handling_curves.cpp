#include "core/race/wheel_force_settings.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/r5900_math.h"
#include <string.h>
#include "core/system/unit_arena_64.h"
#include <new>

struct WheelResponse {
    ScaledCurve base;
    float x[8], y[8];
    SplineTable table;
    float speed[3];
};

struct CarWheelLimits;
void normalizeWheelLimits(CarWheelLimits *cfg);
void initSpeedForces(const WheelForceSettings *settings);

extern WheelForceSettings wheelForceSettings;
WheelResponse frontResponse[4] __attribute__((aligned(16), section(".bss"))) = { { { { 0.0f } } } };
WheelResponse rearResponse[4] __attribute__((aligned(16), section(".bss"))) = { { { { 0.0f } } } };
WheelResponse extraResponse[4] __attribute__((aligned(16), section(".bss"))) = { { { { 0.0f } } } };
struct SpeedResponse {
    float initial, lowSpeed, lowValue, highSpeed, highValue, pad14;
};
SpeedResponse speedResponse __attribute__((aligned(16), section(".bss"))) = { 0.0f };

void initializeScaledCurve(ScaledCurve *curve, const CurveSamples *samples, int mode, float scaleX, float scaleY) {
    const unsigned char *ys = samples->y, *xs = samples->x;
    SplineTable *table = &curve->table;
    float *x = curve->x, *y = curve->y;
    int count = samples->count;
    for (int i = 0; i < count; ++i) {
        x[i] = xs[i] * scaleX;
        y[i] = ys[i] * scaleY;
    }
    table->initialize(count, x, y, mode ? 2 : 0, 0);
}

void buildResponseCurve(WheelResponse *curve, const ResponseSamples *samples, int mode,
                        float scaleX, float negativeScale, float positiveScale) {
    const unsigned char *nx = samples->negativeX;
    const unsigned char *py = samples->positiveY;
    const unsigned char *px = samples->positiveX;
    const unsigned char *ny = samples->negativeY;
    SplineTable *table = &curve->table;
    float *x = curve->x;
    float *y = curve->y;
    int negative = samples->base.negativeCount;
    int positive = samples->base.positiveCount;
    int i;
    // The packed negative half runs outward from zero; the spline needs increasing x.
    for (i = 0; i < negative; ++i) {
        int j = negative - (i + 1);
        x[i] = -float(nx[j]) * scaleX;
        y[i] = ny[j] * negativeScale;
    }
    for (i = 0; i < positive; ++i) {
        x[i + negative] = px[i] * scaleX;
        y[i + negative] = py[i] * positiveScale;
    }
    table->initialize(negative + positive, x, y, mode ? 2 : 0, 0);
}

void loadSpeedCurve(float *params, const unsigned char *data) {
    params[30] = data[32] * 0.01f;
    float threshold = data[33] * 0.2777778f;
    params[31] = threshold / 50.000004f;
    params[32] = data[34] * 0.01f * 50.000004f / (27.777779f - threshold);
}

extern "C" void initRacePhysicsGlobals() {
    normalizeWheelLimits(reinterpret_cast<CarWheelLimits *>(&wheelForceSettings));

    // Each bank has four surface groups, with separate angle and slip curves.
    for (int i = 0; i < 4; ++i) {
        {
            WheelResponse *curve = &frontResponse[i];
            memset(curve, 0, sizeof(*curve));
            float scale = wheelForceSettings.front[i].base.flags == 0 ? 0.0034906585f : 0.11111112f;
            initializeScaledCurve(&curve->base, &wheelForceSettings.front[i].base, 0, scale,
                                  wheelForceSettings.front[i].scale / 2550.0f);
            scale = wheelForceSettings.front[i].speedMode == 0 ? 0.003921569f : 0.05555556f;
            buildResponseCurve(curve, &wheelForceSettings.front[i], 0, scale,
                               wheelForceSettings.front[i].negativeScale / 2550.0f,
                               wheelForceSettings.front[i].positiveScale / 2550.0f);
            loadSpeedCurve(reinterpret_cast<float *>(curve),
                           reinterpret_cast<const unsigned char *>(&wheelForceSettings.front[i]));
        }
        {
            WheelResponse *curve = &rearResponse[i];
            memset(curve, 0, sizeof(*curve));
            float scale = wheelForceSettings.rear[i].base.flags == 0 ? 0.0034906585f : 0.11111112f;
            initializeScaledCurve(&curve->base, &wheelForceSettings.rear[i].base, 0, scale,
                                  wheelForceSettings.rear[i].scale / 2550.0f);
            scale = wheelForceSettings.rear[i].speedMode == 0 ? 0.003921569f : 0.05555556f;
            buildResponseCurve(curve, &wheelForceSettings.rear[i], 0, scale,
                               wheelForceSettings.rear[i].negativeScale / 2550.0f,
                               wheelForceSettings.rear[i].positiveScale / 2550.0f);
            loadSpeedCurve(reinterpret_cast<float *>(curve),
                           reinterpret_cast<const unsigned char *>(&wheelForceSettings.rear[i]));
        }
        {
            WheelResponse *curve = &extraResponse[i];
            memset(curve, 0, sizeof(*curve));
            float scale = wheelForceSettings.extra[i].base.flags == 0 ? 0.0034906585f : 0.11111112f;
            initializeScaledCurve(&curve->base, &wheelForceSettings.extra[i].base, 0, scale,
                                  wheelForceSettings.extra[i].scale / 2550.0f);
            scale = wheelForceSettings.extra[i].speedMode == 0 ? 0.003921569f : 0.05555556f;
            buildResponseCurve(curve, &wheelForceSettings.extra[i], 0, scale,
                               wheelForceSettings.extra[i].negativeScale / 2550.0f,
                               wheelForceSettings.extra[i].positiveScale / 2550.0f);
            loadSpeedCurve(reinterpret_cast<float *>(curve),
                           reinterpret_cast<const unsigned char *>(&wheelForceSettings.extra[i]));
        }
    }
    initSpeedForces(&wheelForceSettings);
    SpeedForceSettings *s = &wheelForceSettings.speed;
    speedResponse.initial = s->initial * 0.1f;
    speedResponse.lowSpeed = s->lowSpeed * 2.777778f;
    speedResponse.highSpeed = s->highSpeed * 2.777778f;
    speedResponse.lowValue = s->lowValue * 0.1f;
    speedResponse.highValue = s->highValue * 0.1f;
}

float raceSine(float angle);
float raceCosine(float angle);

static inline float clampResponse(float value) {
    if (value < 0.0f) value = 0.0f;
    else if (value > 1.0f) value = 1.0f;
    return value;
}

void updateEngineWear(CarPhysics *car) {
    CarStateSub *state = &car->state;
    EngineCondition *condition = &state->condition;
    float total = 0.0f;
    for (int i = 0; i < 4; ++i) {
        WheelState *wheel = &state->wheels[i];
        if (wheel->load != 0.0f)
            wheel->speedForceEnabled = raceFramesPerSecond / 10;
        else if (wheel->speedForceEnabled)
            --wheel->speedForceEnabled;
        if (!wheel->speedForceEnabled) {
            wheel->surfaceWear = 0.0f;
            wheel->surfaceScaleX = 0.0f;
            wheel->surfaceScaleY = 1.0f;
            continue;
        }

        int group = 0;
        switch (wheel->surface) {
        case 2: case 3: case 4: case 5:
            group = 1;
            break;
        case 6: case 12: case 13: case 14:
            group = 2;
            break;
        }

        // Resolve motion in the steered wheel frame before looking up the surface curves.
        float angle = state->orientation[i].slipAngle;
        if (angle < 0.0f) angle = -angle;
        float steer = wheel->steer;
        float lateralComponent = raceSine(steer) * wheel->lateralSpeed;
        float lateral = lateralComponent + raceCosine(steer) * wheel->longitudinalSpeed;
        if (lateral < 0.0f) lateral = -lateral;
        float slip = wheel->slipInput;
        float x, y;
        float heading = wheel->steer;
        float longitudinal = raceSine(heading) * wheel->longitudinalSpeed;
        longitudinal -= raceCosine(heading) * wheel->lateralSpeed;
        float rolling = wheel->rollingSpeed;
        float delta = longitudinal - rolling;
        if (longitudinal < 0.0f) delta = -delta;

        if (wheel->surface != 1 && wheel->surface != 13) {
            x = wheelForceSettings.front[group].base.flags == 0 ? angle : lateral;
            x = frontResponse[group].base.table.evaluateLinear(x);
            y = wheelForceSettings.front[group].speedMode == 0 ? slip : delta;
            y = frontResponse[group].table.evaluateLinear(y);
            y = eeSqrtf(y * y + x * x);
            x = wheel->bumpScale - frontResponse[group].speed[1];
            if (x > 0.0f) y += x * frontResponse[group].speed[2];
            if (y != 0.0f) y += frontResponse[group].speed[0];
            wheel->surfaceScaleX = y;

            x = wheelForceSettings.rear[group].base.flags == 0 ? angle : lateral;
            x = rearResponse[group].base.table.evaluateLinear(x);
            y = wheelForceSettings.rear[group].speedMode == 0 ? slip : delta;
            y = rearResponse[group].table.evaluateLinear(y);
            float scale = rearResponse[group].speed[0] + eeSqrtf(y * y + x * x);
            x = wheel->bumpScale - rearResponse[group].speed[1];
            if (x > 0.0f) scale += x * rearResponse[group].speed[2];
            wheel->surfaceScaleY = scale;
        } else {
            SpeedResponse *r = &speedResponse;
            float speed = wheel->load / 2450.0f - 0.25f;
            if (speed < 0.0f) speed = 0.0f;
            else if (speed > 1.0f) speed = 1.0f;
            float load = speed;
            speed = wheel->rollingSpeed;
            if (speed < 0.0f) speed = -wheel->rollingSpeed;
            float gain = clampResponse((speed - 1.388889f) * 0.144f);
            wheel->surfaceScaleX = gain * load * r->initial;
            float scale;
            if (speed <= r->lowSpeed)
                scale = r->lowValue;
            else if (speed >= r->highSpeed)
                scale = r->highValue;
            else
                scale = r->lowValue + (speed - r->lowSpeed) * (r->highValue - r->lowValue)
                                           / (r->highSpeed - r->lowSpeed);
            wheel->surfaceScaleY = scale;
        }

        // The wear response applies even on surfaces with speed-based contact scaling.
        x = wheelForceSettings.extra[group].base.flags == 0 ? angle : lateral;
        x = extraResponse[group].base.table.evaluateLinear(x);
        y = wheelForceSettings.extra[group].speedMode == 0 ? slip : delta;
        y = extraResponse[group].table.evaluateLinear(y);
        y = eeSqrtf(y * y + x * x);
        x = wheel->bumpScale - extraResponse[group].speed[1];
        if (x > 0.0f) y += x * extraResponse[group].speed[2];
        if (y != 0.0f) y += extraResponse[group].speed[0];
        if (y > 1.0f) y = 1.0f;
        wheel->surfaceWear = y;
        if (group) total += y;
    }
    if (!car->conductor->getCourseIndex())
        total *= 8.0f;
    condition->addWear(total * 0.001f * car->distanceScale);
}
