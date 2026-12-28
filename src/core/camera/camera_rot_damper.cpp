#include "core/camera/rotation_damper.h"
#include "core/race/dynamics_conductor.h"
#include "core/system/pdi_math.h"
#include "core/system/rtti_runtime.h"

extern const VirtualSlot rotationDamperDispatch[];
float shotSpringGain(unsigned int spring);

float shotHeadingDelta(float angle, float reference) {
    float delta = angle - reference;
    if (180.0f < delta) {
        delta -= 360.0f;
    }
    if (delta < -180.0f) {
        delta += 360.0f;
    }
    return delta;
}

float normalizeShotHeading(float angle) {
    int turns;
    if (angle > 360.0f) {
        turns = (int)(angle / 360.0f);
        angle -= turns * 360.0f;
    }
    if (angle < 0.0f) {
        angle = -angle;
        turns = (int)(angle / 360.0f);
        angle -= turns * 360.0f;
        angle = 360.0f - angle;
    }
    return angle;
}

void ShotCurve::configure(float start, float end, float frames) {
    cubic = (double)start + end - 2.0 * (1.0 / frames);
    quadratic = -2.0 * start - end + 3.0 * (1.0 / frames);
    linear = start;
    duration = frames;
}

float ShotCurve::evaluate(float t) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return ((cubic * t + quadratic) * t + linear) * t * duration;
}

void ShotAngleHistory::reset(float angle) {
    for (int i = 0; i < 128; ++i) {
        angles[i] = 0.0f;
        deltas[i] = 0.0f;
    }
    angles[0] = angle;
    count = 0;
    curve.configure(1.0f, 0.0f, 2.0f);
}

void ShotAngleHistory::push(float angle) {
    if (count < 128) ++count;
    for (int i = 127; i > 0; --i) {
        angles[i] = angles[i - 1];
        deltas[i] = deltas[i - 1];
    }
    angles[0] = angle;
    deltas[0] = 0.0f;
    if (count >= 2) deltas[0] = shotHeadingDelta(angles[0], angles[1]);
}

float ShotAngleHistory::predict(float rate) {
    float angle = angles[0];
    if (count > 0) {
        for (int i = 0; i < count; ++i) {
        }
    }
    float step = deltas[0] * 5.0f;
    angle += step;
    if (step > 0.0f) step = rate * curve.evaluate(step / (rate * 3.0f));
    if (step < 0.0f) step = -rate * curve.evaluate(-step / (rate * 3.0f));
    return angle + step;
}

RotationDamperState *initRotationDamper(RotationDamperState *damper) {
    damper->dispatch = rotationDamperDispatch;
    damper->spring.seed = 0x87654321;
    damper->limit = 90.0f;
    damper->angle = 0.0f;
    damper->velocity = 0.0f;
    return damper;
}

extern "C" void destroyRotationDamper(RotationDamperState *damper, int flags) {
    damper->dispatch = rotationDamperDispatch;
    if (flags & 1) {
        operator delete(damper);
    }
}

extern "C" float resetRotationDamper(RotationDamperState *damper, int mode, float angle, float target, float gain, float scale) {
    switch (mode) {
    case 0:
        damper->angle = angle;
        break;
    case 1: {
        float k = gain * 0.4f;
        angle -= scale * (k * raceSine(angle * 3.14159274f / 180.0f));
        damper->angle = angle;
        break;
    }
    default:
        damper->angle = angle;
        break;
    }
    damper->history.reset(target);
    damper->history.push(angle);
    damper->velocity = shotHeadingDelta(angle, target);
    damper->spring.reset();
    damper->mode = mode;
    damper->curve.configure(1.0f, 0.0f, 2.0f);
    return angle;
}

extern "C" void stepRotationDamper(RotationDamperState *damper, int snap, float targetAngle, float limit, float gain) {
    ShotSpring *spring = &damper->spring;
    spring->step(1.0f);
    damper->limit = limit;
    switch (damper->mode) {
    case 0:
        break;
    case 1: {
        float amp = (gain * 0.4f) * limit;
        targetAngle -= amp * raceSine(targetAngle * 3.14159274f / 180.0f);
        break;
    }
    }
    damper->history.push(targetAngle);
    float cur = damper->history.predict(limit);
    float diff = shotHeadingDelta(targetAngle, damper->angle) + (cur - targetAngle);
    float g = shotSpringGain((unsigned int)spring);
    float k = (g + 1.0f) * 0.5f + 0.2f;
    if (snap) {
        k = 1.0f;
    }
    float acc = ((k * 300.0f) * diff + damper->velocity * (-30.0f)) / 60.0f;
    float dv = acc + acc;
    if (!snap) {
        if (dv > 0.0f) {
            if (dv > 25.0f) {
                dv = 25.0f;
            }
        } else {
            if (dv < -25.0f) {
                dv = -25.0f;
            }
        }
    }
    float v = damper->velocity + dv;
    damper->velocity = v;
    if (v < 0.0f) {
        if (v < -250.0f) {
            damper->velocity = -250.0f;
        }
    } else {
        if (v > 250.0f) {
            damper->velocity = 250.0f;
        }
    }
    damper->angle = normalizeShotHeading(damper->angle + damper->velocity / 60.0f);
}

float rotationDamperAngle(unsigned int damper) {
    return reinterpret_cast<const RotationDamperState *>(damper)->angle;
}

extern "C" float rotationDamperSpringGain(void *damper) {
    return shotSpringGain(reinterpret_cast<unsigned int>(&reinterpret_cast<RotationDamperState *>(damper)->spring));
}

float rotationDamperLimit(unsigned int damper) {
    return reinterpret_cast<const RotationDamperState *>(damper)->velocity;
}

__asm__(".comm __ti15CameraRotDamper,8,8");

extern "C" {
extern int __ti15CameraRotDamper[2];
void *__tf15CameraRotDamper(void);
void slot___tf15CameraRotDamper() __asm__("__tf15CameraRotDamper");
void slot_destroyRotationDamper() __asm__("destroyRotationDamper");
}

extern const VirtualSlot rotationDamperDispatch[] = {
    VIRTUAL_SLOT(__tf15CameraRotDamper),
    VIRTUAL_SLOT(destroyRotationDamper),
};

extern "C" void *__tf15CameraRotDamper(void) {
    if (!__ti15CameraRotDamper[0]) {
        __rtti_user(__ti15CameraRotDamper, "15CameraRotDamper");
    }
    return __ti15CameraRotDamper;
}
