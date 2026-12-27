#include "core/camera/battle_focus.h"
#include "core/race/car_physics.h"
#include "core/system/pdistd_random.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include <new>

// Interest boosts are tested once per frame.
static const float frameSeconds = 1.0f / raceFramesPerSecond;
CameraRankWeight cameraRankWeights[6] = {
    {400.0f, frameSeconds,         1.5f},
    {300.0f, 0.60f * frameSeconds, 0.95f},
    {200.0f, 0.40f * frameSeconds, 0.85f},
    {100.0f, 0.34f * frameSeconds, 0.75f},
    {100.0f, 0.28f * frameSeconds, 0.70f},
    {100.0f, 0.20f * frameSeconds, 0.65f}
};

void CameraBattleFocus::reset(const RaceBattleContext *race, int car, int mode) {
    seed = (unsigned)shotRandomSeed();
    target = car;
    previous = car;
    pending = false;
    frames = 0;
    int i;
    for (i = 0; i < 7; ++i) {
        scores[i].interest = 0.0f;
        scores[i].battle = 0.0f;
        scores[i].cooldown = 0;
    }
    if (!race) return;
    int count = race->carList->count;
    int rank;
    switch (mode) {
    case 1:
        for (i = 0; i < count; ++i) {
            rank = race->carList->cars[i]->physics->rank - 1;
            if (rank < 0) rank = 0;
            if (rank > 5) rank = 5;
            if (rank == 0) scores[i].interest = 1200.0f;
        }
        break;
    case 0:
        for (i = 0; i < count; ++i)
            if (i == car) scores[i].interest = 1200.0f;
        break;
    case 2:
    default:
        for (i = 0; i < count; ++i) {
            rank = race->carList->cars[i]->physics->rank - 1;
            if (rank < 0) rank = 0;
            if (rank > 5) rank = 5;
            scores[i].interest = cameraRankWeights[rank].initial;
        }
        break;
    }
}

void CameraBattleFocus::update(const RaceBattleContext *race, const ShotState *shot,
                               const CameraBattleWatcher *watcher, int selection) {
    unsigned *random = &seed;
    int count = race->carList->count;
    int car = shot->first;
    int rival = watcher->slots[car].getActiveTarget();
    ++frames;
    int i;
    switch (selection) {
    case 1:
        for (i = 0; i < count; ++i) {
            int rank = watcher->carToRank[i];
            scores[i].interest = 0.0f;
            scores[i].battle = 0.0f;
            if (rank == 0) scores[i].interest = 1200.0f;
        }
        break;
    case 0:
        for (i = 0; i < count; ++i) {
            scores[i].interest = 0.0f;
            scores[i].battle = 0.0f;
            if (i == car) scores[i].interest = 1200.0f;
        }
        break;
    case 2:
    default:
        for (i = 0; i < count; ++i) {
            int rank = watcher->carToRank[i];
            if (rank < 0) rank = 0;
            if (rank > 5) rank = 5;
            if (car == i || rival == i) {
                scores[i].interest -= 2.0f / raceFramesPerSecond;
            } else {
                pdistd::nextRandom(random);
                if (pdistd::randFloat01(random) < cameraRankWeights[rank].boostChance)
                    scores[i].interest += 10.0f;
            }
        }
        for (; i < 7; ++i) {
            scores[i].interest = 0.0f;
            scores[i].battle = 0.0f;
        }
        for (i = 0; i < count; ++i) {
            int rank = watcher->carToRank[i];
            int oldRank = watcher->prevCarToRank[i];
            if (oldRank < 0) continue;
            if (scores[i].cooldown > 0) --scores[i].cooldown;
            else if (rank < oldRank) scores[i].interest += 150.0f;
            else if (rank > oldRank) scores[i].interest -= 100.0f;
        }
        for (i = 0; i < count; ++i) {
            if (scores[i].interest < 0.0f) scores[i].interest = 0.0f;
            if (scores[i].interest > 1200.0f) scores[i].interest = 1200.0f;
        }
        for (i = 0; i < count; ++i) {
            int rank = watcher->carToRank[i];
            if (rank < 0) rank = 0;
            if (rank > 5) rank = 5;
            float bonus = 0.0f;
            switch (watcher->slots[i].state) {
            case 1: bonus = 100.0f; break;
            case 2: bonus = 400.0f; break;
            case 3: bonus = 200.0f; break;
            }
            scores[i].battle = bonus * cameraRankWeights[rank].battleScale;
        }
        break;
    }

    // After scoring, selection is a gate: first for a cut, then for each
    // candidate. Sample every half second; cut probability rises from 4 s to 30 s.
    selection = 0;
    if (!pending) {
        float chance = frames - 4 * raceFramesPerSecond;
        chance /= 26.0f * raceFramesPerSecond;
        if (chance < 0.0f) chance = 0.0f;
        if (chance > 1.0f) {
            chance = 1.0f;
            selection = 1;
        }
        if (frames % (raceFramesPerSecond / 2) == 0) {
            float sample = pdistd::randFloat01(random);
            if (sample >= 1.0f) sample = 0.0f;
            if (sample < chance) selection = 1;
        }
    }
    if (selection) {
        int best = target;
        float high = scores[best].interest + scores[best].battle;
        for (i = 0; i < count; ++i) {
            selection = mapCarStatus(reinterpret_cast<MapCar *>(race->carList->cars[i]->physics)) == 3;
            float score = scores[i].interest + scores[i].battle;
            if (score > high && selection) {
                high = score;
                best = i;
            }
        }
        if (best != target) {
            target = best;
            pending = true;
        }
    }
}

// Completes a cut to the new target, fading the interest of the other cars.
void CameraBattleFocus::commitTarget(const RaceBattleContext *race, const CameraBattleWatcher *watcher) {
    int count = race->carList->count;
    int old = previous;
    int rank = watcher->carToRank[old];
    previous = target;
    scores[target].interest += 200.0f;
    pending = false;
    frames = 0;
    if (rank < 0) rank = 0;
    if (rank > 5) rank = 5;
    float decay = 1.0f;
    switch (watcher->slots[target].state) {
    case 1: decay = 0.98f; break;
    case 2: decay = 0.84f; break;
    case 3: decay = 0.95f; break;
    }
    int i;
    for (i = 0; i < count; ++i)
        if (i != target) scores[i].interest *= decay;
    scores[old].interest = cameraRankWeights[rank].initial;
    for (i = 0; i < count; ++i) {
        if (scores[i].interest < 0.0f) scores[i].interest = 0.0f;
        if (scores[i].interest > 1200.0f) scores[i].interest = 1200.0f;
    }
}
