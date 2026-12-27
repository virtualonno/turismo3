#include "core/camera/shot_bank.h"
#include "core/race/car_physics.h"
#include "core/system/pdistd_random.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include <new>

static inline CameraCueSource *cueSource(ShotRace *race) {
    return reinterpret_cast<CameraCueSource *>(getRaceEntryLabel(reinterpret_cast<char *>(race)));
}

int cameraBlendReady(int mode, float weight) {
    int ready = mode == 1;
    if (weight < 0.5f)
        ready = 0;
    return ready;
}

void ShotBank::updateCueTime(ShotRace *race) {
    CameraCueSource *source = cueSource(race);
    int single = ranges[0].start() == 1;
    int ready = cameraBlendReady(ranges[0].start(), weight);
    float times[5];
    times[1] = source->timeToCue(1);
    times[2] = source->timeToCue(2);
    times[3] = source->timeToCue(3);
    times[4] = source->timeToCue(4);
    float time;
    if (single) {
        time = ready ? times[4] : times[3];
    } else {
        time = times[3];
        if (useSecond && times[2] < time) time = times[2];
        if (useFirst && times[1] < time) time = times[1];
    }
    cueTime = time;
    if (time > 80.0f) cueTime = (float)countdown / raceFramesPerSecond;
}

void ShotBank::updateCues(ShotRace *race) {
    CameraCueSource *source = cueSource(race);
    unsigned *random = &seed;
    // The threshold really exceeds one; the draws still advance the shot seed.
    float chance = 10.5f;
    int single = ranges[0].start() == 1;
    int ready = cameraBlendReady(ranges[0].start(), weight);
    pdistd::nextRandom(random);
    cue = 0;
    if (race->startDelay > 0) countdown = 2 * raceFramesPerSecond;
    int upcoming = 0;
    for (int i = 1; i <= 6; ++i) {
        int check = 0;
        if (ready) {
            if (i == 4) check = 1;
        } else {
            if (i == 2 || i == 3) check = 1;
        }
        if (check && source->timeToCue(i) < 80.0f) upcoming = 1;
    }
    if (!upcoming && --countdown < 0) {
        countdown = 2 * raceFramesPerSecond;
        cue = 1;
    }
    if (source->triggered(4)) {
        reverse = 0;
        alternate = 0;
        alternatePhase = 0;
    }
    if (source->triggered(5)) {
        reverse = 1;
        alternate = 0;
        alternatePhase = 0;
    }
    if (source->triggered(6)) {
        reverse = 0;
        pdistd::nextRandom(random);
        if (pdistd::randFloat01(random) < chance) {
            alternate = 1;
            alternatePhase = 0;
        }
    }
    if (source->triggered(7)) {
        reverse = 1;
        pdistd::nextRandom(random);
        if (pdistd::randFloat01(random) < chance) {
            alternate = 1;
            alternatePhase = 0;
        }
    }
    changeTarget = 0;
    if (source->triggered(8)) {
        changeTarget = 1;
        nextTarget = 1;
    }
    if (source->triggered(9)) {
        changeTarget = 1;
        nextTarget = 0;
    }
    if (single) {
        if (ready) {
            if (source->triggered(4)) cue = 4;
        } else if (source->triggered(3)) cue = 3;
    } else {
        if (source->triggered(3)) cue = 3;
        if (source->triggered(1) && !ready) {
            useFirst = 0;
            if (alternate) {
                useFirst = 1;
                cue = 1;
            }
        }
        if (source->triggered(2) && !ready) {
            if (useSecond) cue = 2;
            useSecond = 1;
            if (reverse) {
                pdistd::nextRandom(random);
                if (pdistd::randFloat01(random) < 0.5f) useSecond = 0;
            }
        }
    }
}
