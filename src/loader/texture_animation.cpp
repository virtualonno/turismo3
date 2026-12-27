#include "loader/texture_set.h"

namespace pdistd {

static inline float magnitude(float value) {
    __asm__("abs.s %0, %1" : "=f"(value) : "f"(value));
    return value;
}

// Advance the animation by delta seconds in either direction. A key with a
// negative duration holds playback there until its hold is released.
inline void PaletteAnim::step(float delta) {
    if (playState > 0)
        return;

    float prev = elapsed;
    float t = prev + delta;
    float d;
    while ((d = magnitude(keys[curKey].duration)) <= t) {
        t -= d;
        curKey = nextKey;
        switch (loopMode) {
        case 0:
            if (curKey == keyCount - 1)
                nextKey = 0;
            else
                nextKey = curKey + 1;
            break;
        case 1:
            if (curKey == 0)
                direction = 1;
            else if (curKey == keyCount - 1)
                direction = -1;
            nextKey = curKey + direction;
            break;
        case 2:
            if (curKey == keyCount - 1)
                goto finish;
            nextKey = curKey + 1;
            break;
        }
        if (keys[curKey].duration < 0.0f)
            playState++;
        if (playState > 0) {
            t = 0.0f;
            goto finish;
        }
    }

    while (t < 0.0f) {
        if (keys[curKey].duration < 0.0f && prev > 0.0f)
            playState++;
        if (playState > 0) {
            t = 0.0f;
            goto finish;
        }
        nextKey = curKey;
        switch (loopMode) {
        case 0:
            if (curKey == 0)
                curKey = keyCount - 1;
            else
                curKey = curKey - 1;
            break;
        case 1:
            if (curKey == 0)
                direction = -1;
            else if (curKey == keyCount - 1)
                direction = 1;
            curKey = curKey - direction;
            break;
        case 2:
            if (curKey == 0) {
                nextKey = 1;
                goto finish;
            }
            curKey = curKey - 1;
            break;
        }
        t += magnitude(keys[curKey].duration);
        prev = t;
    }

finish:
    elapsed = t;
    t = t >? 0.0f;
    blendWeight = 1.0f - t / magnitude(keys[curKey].duration);
    dirty = 1;
}

// A negative target steps every animation in the set.
inline void PaletteAnimSet::step(int targetId, float delta) {
    if (!anims)
        return;

    for (int i = 0; i < count; ++i) {
        if (targetId >= 0 && anims[i].id != targetId)
            continue;
        anims[i].step(delta);
    }
}

void TextureSet::stepPaletteAnims(int targetId, float delta) {
    if (animSet)
        animSet->step(targetId, delta);
}

void TextureSet::decrementPaletteAnimLoop(int targetId) {
    PaletteAnimSet *set = animSet;
    if (!set || !set->anims)
        return;

    for (int i = 0; i < set->count; ++i) {
        if (targetId >= 0 && set->anims[i].id != targetId)
            continue;
        set->anims[i].playState--;
    }
}

} // namespace pdistd
