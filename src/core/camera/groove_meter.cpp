#include "core/camera/shot_state.h"
#include "core/graphics/scene_light.h"
#include "core/system/pdistd_random.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"

extern "C" {
void slot___tf17CameraGrooveMeter() __asm__("__tf17CameraGrooveMeter");
void slot_releaseCameraMeter() __asm__("releaseCameraMeter");
}

extern const VirtualSlot grooveMeterVtable[] = {
    VIRTUAL_SLOT(__tf17CameraGrooveMeter),
    VIRTUAL_SLOT(releaseCameraMeter),
};

enum { GrooveDuration = 3 * VideoFrameRate };

struct GrooveMeterStorage {
    char pad00[20];
    unsigned int seed;
    char pad18[128];
    const VirtualSlot *vtable;
};

extern "C" float grooveArcPointX(float base, float radius, float angle) {
    return base + radius * raceSine(angle);
}

extern "C" float grooveArcPointY(float base, float radius, float angle) {
    return base - radius * raceCosine(angle);
}

extern "C" void resetGrooveMeter(void *meter);

extern "C" float grooveArcPointX(float, float, float);
extern "C" float grooveArcPointY(float, float, float);
extern "C" void drawGrooveSegment(float x0, float y0, float x1, float y1);

extern "C" void drawGrooveArc(float cx, float cy, float radius, float startDeg, float sweepDeg) {
    float startRad = startDeg * 3.1415927f / 180.0f;
    float sweepRad = sweepDeg * 3.1415927f / 180.0f;
    float steps = 16.0f;
    while (1) {
        float halfAngle = 6.2831855f / steps;
        if (radius * (raceCosine(halfAngle) / raceSine(halfAngle)) < 8.0f) {
            break;
        }
        steps += steps;
    }
    float ang = 0.0f;
    float step = 6.2831855f / steps;
    float px = grooveArcPointX(cx, radius, startRad + ang);
    float py = grooveArcPointY(cy, radius, startRad + ang);
    do {
        ang += step;
        float x0 = px;
        float y0 = py;
        float cur = ang + startRad;
        px = grooveArcPointX(cx, radius, cur);
        py = grooveArcPointY(cy, radius, cur);
        drawGrooveSegment(x0, y0, px, py);
    } while (ang <= sweepRad);
}

extern "C" void *initDirectorMeter(void *meter) {
    GrooveMeterStorage *m = (GrooveMeterStorage *)meter;
    m->vtable = grooveMeterVtable;
    m->seed = 0x87654321;
    resetGrooveMeter(m);
    return m;
}


extern "C" void releaseCameraMeter(void *meter, int flags) {
    GrooveMeterStorage *m = (GrooveMeterStorage *)meter;
    m->vtable = grooveMeterVtable;
    if (flags & 1) {
        __builtin_delete(meter);
    }
}

long shotRandomSeed();
extern "C" void triggerGrooveMeter(void *meter, float val1, float val2);

extern "C" void resetGrooveMeter(void *meter) {
    struct Meter {
        int timer;
        char pad04[16];
        int seed;
    };
    Meter *m = (Meter *)meter;
    m->seed = (int)shotRandomSeed();
    triggerGrooveMeter(m, 0.0f, 0.0f);
    m->timer = 0;
}

extern "C" void triggerGrooveMeter(void *meter, float val1, float val2) {
    struct Ring {
        float radius;
        float angle;
        float sweep;
        float dirSpeed;
    };
    struct Meter {
        int timer;
        float phase;
        float speed;
        float val1;
        float val2;
        unsigned int seed;
        Ring rings[8];
    };
    Meter *m = (Meter *)meter;
    if (val1 < 0.0f) {
        val1 = 0.0f;
    }
    if (val1 > 1.0f) {
        val1 = 1.0f;
    }
    if (val2 < 0.0f) {
        val2 = 0.0f;
    }
    if (val2 > 1.0f) {
        val2 = 1.0f;
    }
    m->val1 = val1;
    m->timer = GrooveDuration;
    m->phase = 0.0f;
    m->speed = val2 * 5.0f + 0.2f;
    m->val2 = val2;
    for (int i = 0; i < 8; ++i) {
        pdistd::nextRandom(&m->seed);
        m->rings[i].radius = (float)i * 10.0f + 50.0f + pdistd::randFloat01(&m->seed) * 2.0f;
        pdistd::nextRandom(&m->seed);
        m->rings[i].angle = normalizeShotHeading(pdistd::randFloat01(&m->seed) * 360.0f);
        pdistd::nextRandom(&m->seed);
        m->rings[i].sweep = pdistd::randFloat01(&m->seed) * 200.0f + 80.0f;
        pdistd::nextRandom(&m->seed);
        m->rings[i].dirSpeed = pdistd::randFloat01(&m->seed) * 2.0f + 1.0f;
        pdistd::nextRandom(&m->seed);
        if (pdistd::randFloat01(&m->seed) < 0.5f) {
            m->rings[i].dirSpeed = -m->rings[i].dirSpeed;
        }
    }
}

extern "C" void stepGrooveMeter(void *meter) {
    struct Meter {
        int timer;
        float phase;
        float speed;
    };
    Meter *m = (Meter *)meter;
    if (m->timer > 0) {
        --m->timer;
    }
    m->phase = normalizeShotHeading(m->phase + m->speed);
}

extern "C" void pglColor4f(float r, float g, float b, float a);

extern "C" void drawGrooveMeter(void *meter) {
    struct Ring {
        float radius;
        float angle;
        float sweep;
        float dirSpeed;
    };
    struct Meter {
        int timer;
        float phase;
        float speed;
        float val1;
        float val2;
        unsigned int seed;
        Ring rings[8];
    };
    Meter *m = (Meter *)meter;
    if (m->timer <= 0) {
        return;
    }
    float scale = (float)m->timer / (float)GrooveDuration;
    scale = (float)((double)(scale * scale * scale * scale * scale * scale * scale * scale) * 2.0 + 1.0);
    float alpha = (float)m->timer / (GrooveDuration * 0.5f);
    float intensity = m->val2;
    if (alpha > 1.0f) {
        alpha = 1.0f;
    }
    if (alpha < 0.0f) {
        alpha = 0.0f;
    }
    pglColor4f(intensity * 0.5f + 0.2f, 0.8f - intensity * 0.6f, 0.5f - intensity * 0.5f, alpha);
    for (int i = 0; i < 8; ++i) {
        drawGrooveArc(
            320.0f,
            224.0f,
            m->rings[i].radius * scale,
            m->rings[i].angle + m->phase * m->rings[i].dirSpeed,
            m->rings[i].sweep);
    }
}

__asm__(".comm __ti17CameraGrooveMeter,8,8");

extern "C" {
extern int __ti17CameraGrooveMeter[2];

void *__tf17CameraGrooveMeter(void) {
    if (!__ti17CameraGrooveMeter[0]) {
        __rtti_user(__ti17CameraGrooveMeter, "17CameraGrooveMeter");
    }
    return __ti17CameraGrooveMeter;
}
}
