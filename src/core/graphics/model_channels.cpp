#include "core/graphics/texture_channels.h"
#include "core/graphics/model_resource.h"
#include "core/race/r5900_math.h"

enum PalettePlayback { RepeatKeys, ReflectKeys, StopAtEnd };

// A negative key time marks a hold; its magnitude is still the blend duration.
static inline float keyDuration(float time) {
    __asm__("abs.s %0, %1" : "=f"(time) : "f"(time));
    return time;
}

// Advances one channel by step seconds in either direction.
static inline void stepChannel(PaletteChannel *channel, float step) {
    if (channel->holdCount > 0) return;
    float previous = channel->time;
    float time = previous + step;
    float duration;
    while ((duration = keyDuration(channel->keys[channel->first].time)) <= time) {
        time -= duration;
        channel->first = channel->second;
        switch (channel->mode) {
        case RepeatKeys:
            if (channel->first == channel->keyCount - 1) channel->second = 0;
            else channel->second = channel->first + 1;
            break;
        case ReflectKeys:
            if (!channel->first) channel->active = 1;
            else if (channel->first == channel->keyCount - 1) channel->active = -1;
            channel->second = channel->first + channel->active;
            break;
        case StopAtEnd:
            if (channel->first == channel->keyCount - 1) goto blend;
            channel->second = channel->first + 1;
            break;
        }
        if (channel->keys[channel->first].time < 0.0f) ++channel->holdCount;
        if (channel->holdCount > 0) {
            time = 0.0f;
            goto blend;
        }
    }
    while (time < 0.0f) {
        if (channel->keys[channel->first].time < 0.0f && previous > 0.0f) ++channel->holdCount;
        if (channel->holdCount > 0) {
            time = 0.0f;
            goto blend;
        }
        channel->second = channel->first;
        switch (channel->mode) {
        case RepeatKeys:
            if (!channel->first) channel->first = channel->keyCount - 1;
            else channel->first = channel->first - 1;
            break;
        case ReflectKeys:
            if (!channel->first) channel->active = -1;
            else if (channel->first == channel->keyCount - 1) channel->active = 1;
            channel->first = channel->first - channel->active;
            break;
        case StopAtEnd:
            if (!channel->first) {
                channel->second = 1;
                goto blend;
            }
            channel->first = channel->first - 1;
            break;
        }
        time += keyDuration(channel->keys[channel->first].time);
        previous = time;
    }
blend:
    channel->time = time;
    time = eeMaxf(time, 0.0f);
    channel->weight = 1.0f - time / keyDuration(channel->keys[channel->first].time);
    channel->dirty = 1;
}

static inline void stepChannels(TextureChannels *set, float step, int id) {
    if (!set->channels) return;
    for (int i = 0; i < set->count; ++i) {
        if (id >= 0 && set->channels[i].id != id) continue;
        stepChannel(&set->channels[i], step);
    }
}

extern "C" void updateModelChannels(TexSlot *texture, float step, int id) {
    if (texture->channels) stepChannels(texture->channels, step, id);
}
