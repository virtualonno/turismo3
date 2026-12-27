#include "ee_hw.h"
#include "core/race/engine_voices.h"
#include "core/camera/shot_bank.h"
#include "core/graphics/transform_channels.h"
#include "core/hud/race_display_timing.h"
#include "core/race/race_entry.h"
#include "game/RaceBase.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include <new>

namespace gameAudio {
InstrumentTone *instrumentTone(int bank, int index);
}

extern float engineGain, engineVolume;
void playInstrumentVoice(InstrumentVoice *voice, float left, float right, int priority, float rate);

static inline float minimum(float a, float b) {
    return ee_min_s(a, b);
}

static inline float maximum(float a, float b) {
    return ee_max_s(a, b);
}

static inline float limitGain(float gain) {
    return gain < -1.0f ? -1.0f : gain > 1.0f ? 1.0f : gain;
}

// The priority number counts up from zero as a voice grows quieter.
static inline int fadePriority(float level) {
    if (level >= 1.0f) return 0;
    int priority = (int)((1.0f - level) * 255.0f);
    return priority < 256 ? priority : 255;
}

static inline float magnitude(float value) {
    return value < 0.0f ? -value : value;
}

static inline void fullLevel(TransformDelta &delta) {
    delta.x = 1.0f;
    delta.y = 1.0f;
    delta.scale = 1.0f;
}

EngineVoices::EngineVoices() : slide(&tires[2]) {
    tires[0].bind(gameAudio::instrumentTone(34, 1));
    tires[1].bind(gameAudio::instrumentTone(35, 1));
    tires[3].bind(gameAudio::instrumentTone(36, 1));
    tires[4].bind(gameAudio::instrumentTone(37, 1));
    slide->bind(gameAudio::instrumentTone(38, 1));
    engine.bind(gameAudio::instrumentTone(38, 2));
    intake.bind(gameAudio::instrumentTone(39, 1));
    exhaust.bind(gameAudio::instrumentTone(39, 2));
    active = 0;
    reverb = 0.125f;
}

EngineVoices::~EngineVoices() {}

void EngineVoices::start() {
    if (!active) {
        active = 1;
    }
}

// Mixes the course's sound sources over every view; the surface under the views sets the reverb.
void EngineVoices::update(ShotRace *race) {
    enum { SurfaceMask = 0x18, SurfaceA = 0x08, SurfaceB = 0x10 };

    CourseData *course = race->course->data;
    TransformTrackSet *tracks = course->tracks;
    if (!tracks) return;
    CourseInfo *info = course->info;
    int i;
    float target, current, step, limit;
    float slideLevel = 0.0f;
    int depth = 0;
    float intakeLevel = 0.0f;
    reinterpret_cast<RaceEntryBase *>(race->grid)->sortByRank();
    ShotBank *shots = reinterpret_cast<ShotBank *>(race->race->cameras());
    ShotDispatch *eye = reinterpret_cast<ShotDispatch *>(shots);
    TransformChannels mix;
    int views = shots->previous;
    mix.reset();
    for (i = 0; i < views; ++i) {
        shots->setCurrent(i);
        ShotVector origin, side, velocity;
        origin.x = eye->transformX();
        origin.y = eye->transformY();
        origin.z = eye->transformZ();
        origin.w = 1.0f;
        ShotView *view = shots->channels[shots->current].view;
        side.x = view->transform[0];
        side.y = view->transform[4];
        side.z = view->transform[8];
        side.w = 1.0f;
        if (view->tracking) {
            velocity.x = origin.x - view->vectors[1].x;
            velocity.y = origin.y - view->vectors[1].y;
            velocity.z = origin.z - view->vectors[1].z;
            velocity.w = 1.0f;
        } else {
            velocity.x = 0.0f;
            velocity.y = 0.0f;
            velocity.z = 0.0f;
            velocity.w = 1.0f;
        }
        TransformChannels heard;
        tracks->evaluate(&heard, reinterpret_cast<TransformScene *>(race), &origin.x, &side.x, &velocity.x);
        CourseQuery query;
        query.x = origin.x;
        query.y = origin.y;
        query.z = origin.z;
        query.hint = -1;
        int surface = info->intersect(&query) ? query.secondary : 0;
        switch (surface & SurfaceMask) {
        case SurfaceA | SurfaceB:
            depth = 1;
            break;
        case SurfaceA:
            slideLevel = 1.0f;
            depth = 2;
            break;
        case SurfaceB:
            intakeLevel = 1.0f;
            depth = 1;
            break;
        case 0:
            break;
        }
        mix.accumulate(heard);
    }
    if (views > 1) depth = 0;
    target = depth ? depth * 0.25f : 0.125f;
    current = reverb;
    step = target - current;
    limit = RaceDisplayTiming::FrameSeconds / 0.6f;
    if (step < 0.0f) step = maximum(step, -limit);
    else step = minimum(step, limit);
    current += step;
    reverb = current;
    depth = (int)(current * 32767.0f);
    pdispu2::setReverbVolume(depth, depth);

    if (tracks->groups[0]->count) fullLevel(mix[0]);
    if (tracks->groups[1]->count) fullLevel(mix[1]);
    TransformDelta *last = &mix[4];
    last->scale = 1.0f;

    float level = engineGain * engineVolume;
    float slideGain = slideLevel * level;
    float intakeGain = intakeLevel * level;
    for (i = 0; i < 5; ++i) {
        if (i == 2) continue;
        float left = limitGain(mix[i].x) * level;
        float right = limitGain(mix[i].y) * level;
        float rate = mix[i].scale;
        float loudest = maximum(left, right);
        if (views != 1) {
            left = right = loudest;
            rate = 1.0f;
        }
        int priority = fadePriority(magnitude(loudest));
        playInstrumentVoice(&tires[i], left, right, priority, rate);
    }
    int priority = fadePriority(magnitude(slideGain));
    playInstrumentVoice(slide, slideGain, 0.0f, priority, 1.0f);
    playInstrumentVoice(&engine, 0.0f, slideGain, priority, 1.0f);
    priority = fadePriority(magnitude(intakeGain));
    playInstrumentVoice(&intake, 0.0f, intakeGain, priority, 1.0f);
    playInstrumentVoice(&exhaust, intakeGain, 0.0f, priority, 1.0f);
}

void EngineVoices::stop() {
    if (active) {
        active = 0;
        for (int i = 0; i < 5; ++i) {
            if (i != 2) {
                tires[i].stop(1);
            }
        }
        slide->stop(1);
        engine.stop(1);
        intake.stop(1);
        exhaust.stop(1);
        reverb = 0.125f;
        pdispu2::setReverbVolume(4095, 4095);
    }
}
