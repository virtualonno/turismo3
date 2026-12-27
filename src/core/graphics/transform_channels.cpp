#include "ee_hw.h"
#include "core/graphics/transform_channels.h"
#include "core/camera/shot_car.h"
#include "core/graphics/scene_light.h"
#include "core/race/car_physics.h"
#include "core/race/r5900_math.h"
#include "core/race/race_course.h"

struct TransformScene {
    char reserved[24];
    ShotList *cars;
};

static inline float minimum(float a, float b) {
    return ee_min_s(a, b);
}

static inline float maximum(float a, float b) {
    return ee_max_s(a, b);
}

void TransformDelta::accumulate(const TransformDelta &delta) {
    x += delta.x;
    y += delta.y;
    scale += delta.scale - 1.0f;
}

void TransformChannels::reset() {
    TransformDelta *p = channels;
    do {
        p->x = 0.0f;
        p->y = 0.0f;
        p->scale = 1.0f;
    } while (++p < channels + 5);
}

void TransformChannels::accumulate(const TransformChannels &source) {
    TransformDelta *out = channels;
    const TransformDelta *in = source.channels;
    do {
        out->accumulate(*in);
        ++out;
    } while (++in < source.channels + 5);
}

void TransformTrack::sample(void *target, int special) {
    CourseInfo *course = (CourseInfo *)target;
    level = special ? 0.0f : 1.0f;
    ends[0].distance = 0.0f;
    ends[1].distance = 0.0f;
    if (!special) return;

    CourseQuery query;
    struct Sample { int found; float distance; } samples[2];
    for (int i = 0; i < 2; ++i) {
        query.x = ends[i].x;
        query.y = ends[i].y;
        query.z = ends[i].z;
        query.hint = -1;
        samples[i].found = course->project(&query);
        samples[i].distance = query.distance;
    }
    if (samples[0].found && samples[1].found) {
        float a = samples[0].distance, b = samples[1].distance;
        if ((a > b && a - b < course->length * 0.5f) ||
            (a < b && b - a > course->length * 0.5f)) {
            float temp = a;
            a = b;
            b = temp;
        }
        ends[0].distance = a;
        ends[1].distance = b;
    }
}

void TransformTrack::evaluate(TransformDelta *out, TransformScene *scene, const float *origin,
                              const float *side, const float *velocity) {
    float volume = 1.0f;
    ShotList *cars = scene->cars;
    float from = ends[0].distance, to = ends[1].distance;
    if (from != to) {
        float share = 1.0f;
        bool wraps = to < from;
        ShotLink *link = cars->first;
        volume = 0.0f;
        for (; link; link = link->next, share *= 0.8f) {
            float position = link->car->progress(0.0f);
            if (!wraps) {
                if (from <= position && position <= to) volume += share;
            } else {
                if (from <= position || position <= to) volume += share;
            }
        }
        if (volume >= 1.0f) volume = 1.0f;
        float current = level;
        if (volume < current)
            current -= minimum(current - volume, 1.0f / raceFramesPerSecond);
        else
            current += minimum(volume - current, 1.0f / raceFramesPerSecond);
        level = volume = current;
    }

    float awayGain = 0.0f, towardGain = 0.0f, pitch = 0.0f;
    for (unsigned int i = 0; i < count; ++i) {
        float dx = sources[i].x - origin[0];
        float dy = sources[i].y - origin[1];
        float dz = sources[i].z - origin[2];
        float gain = sources[i].gain * volume;
        float distance = eeSqrtf(dx * dx + dy * dy + dz * dz);
        if (distance == 0.0f) distance = 1.0f;
        dx /= distance;
        dy /= distance;
        dz /= distance;
        float reference = 32.0f;
        float falloff = distance < reference ? 1.0f : distance / reference;
        gain /= falloff;

        // Metres that sound travels in a frame, for the Doppler shift.
        const float soundSpeed = 331.45f / raceFramesPerSecond;
        float approach = dx * velocity[0] + dy * velocity[1] + dz * velocity[2];
        pitch += (soundSpeed / (soundSpeed - approach) - 1.0f) * gain;

        // Share the gain between the two sides at equal power.
        float pan = (dx * side[0] + dy * side[1] + dz * side[2] + 1.0f) * 0.5f;
        pan = minimum(maximum(pan, 0.0f), 1.0f);
        towardGain += raceCosine((1.0f - pan) * 1.5707964f) * gain;
        awayGain += raceCosine((pan + 0.0f) * 1.5707964f) * gain;
    }
    if (count) pitch /= count;
    out->x += towardGain;
    out->y += awayGain;
    out->scale += pitch;
}

void TransformTracks::relocate(int offset) {
    TransformTrack **p = tracks;
    int left = count;
    if (left > 0) {
        do {
            *p = (TransformTrack *)((char *)*p + offset);
            ++p;
        } while (--left);
    }
}

void TransformTracks::sample(void *target, int special) {
    for (int i = 0; i < count; ++i)
        tracks[i]->sample(target, special);
}

void TransformTracks::evaluate(TransformDelta *out, TransformScene *scene, const float *origin,
                               const float *side, const float *velocity) {
    for (int i = 0; i < count; ++i)
        tracks[i]->evaluate(out, scene, origin, side, velocity);
    if (count) out->scale = (out->scale - 1.0f) / count + 1.0f;
}

void TransformTrackSet::fixup() {
    int delta = (char *)this - (char *)base;
    base = this;
    TransformTracks **p = groups;
    for (int i = 0; i < 5; ++i) {
        groups[i] = (TransformTracks *)((char *)groups[i] + delta);
        (*p++)->relocate(delta);
    }
}

void TransformTrackSet::sample(void *target) {
    for (int i = 0; i < 5; ++i)
        groups[i]->sample(target, i == 3);
}

void TransformTrackSet::evaluate(TransformChannels *out, TransformScene *scene, const float *origin,
                                 const float *side, const float *velocity) {
    out->reset();
    for (int i = 0; i < 5; ++i)
        groups[i]->evaluate(&out->channels[i], scene, origin, side, velocity);
    TransformDelta &middle = out->channels[2];
    middle.x = 1.0f;
    middle.y = 1.0f;
    middle.scale = 1.0f;
}
