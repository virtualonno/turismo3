#include "core/graphics/model_tracks.h"

namespace ModelTracks {

// Track destinations are offsets in a packed model until the model is loaded.
void relocate(Byte **targets, unsigned count, int delta) {
    for (unsigned i = 0; i < count; ++i) targets[i] += delta;
}

// The destination operands are embedded at byte offsets in a command stream.
#define WRITE_FLOAT(target, operand) do { \
    Byte *dst = (target); \
    const Byte *src = (const Byte *)&(operand); \
    dst[0] = src[0]; \
    dst[1] = src[1]; \
    dst[2] = src[2]; \
    dst[3] = src[3]; \
} while (0)

#define WRITE_FRAME(target, operand) do { \
    Byte *dst = (target); \
    const Byte *src = (const Byte *)&(operand); \
    dst[0] = src[0]; \
    dst[1] = src[1]; \
} while (0)

void AngleTrack::rebase(int delta) {
    relocate(targets, count, delta);
}

void AngleTrack::reset() {
    value = initial;
    for (unsigned i = 0; i < count; ++i) {
        WRITE_FLOAT(targets[i], initial);
    }
}

void AngleTrack::advance(float step) {
    if (step == 0.0f) return;
    value += speed * step;
    if (value > 360.0f) value -= 360.0f;
    else if (value < 0.0f) value += 360.0f;
    for (unsigned i = 0; i < count; ++i) {
        WRITE_FLOAT(targets[i], value);
    }
}

void FrameTrack::rebase(int delta) {
    relocate(targets, count, delta);
}

void FrameTrack::reset() {
    value = first;
    unsigned short frame = (int)(initial + 0.5);
    value = initial;
    for (unsigned i = 0; i < count; ++i) {
        WRITE_FRAME(targets[i], frame);
    }
}

void FrameTrack::advance(float step) {
    if (step == 0.0f) return;
    value += speed * step;
    int index = (int)(value + 0.5);
    if (index >= end) {
        index -= end - first;
        value -= end - first;
    }
    unsigned short frame = index;
    for (unsigned i = 0; i < count; ++i) {
        WRITE_FRAME(targets[i], frame);
    }
}

void BlendTrack::rebase(int delta) {
    relocate(targets, count, delta);
}

void BlendTrack::reset() {
    value = initial;
    float pos = (end - first) * value;
    unsigned frame;
    float fraction;
    unsigned *index = &frame;
    float *weight = &fraction;
    *index = (int)pos;
    *weight = pos - *index;
    *index += first;
    for (unsigned i = 0; i < count; ++i) {
        Byte *operand = targets[i];
        WRITE_FLOAT(operand, fraction);
        WRITE_FRAME(operand + 5, frame);
    }
}

void BlendTrack::advance(float step) {
    if (step == 0.0f) return;
    value += speed * step;
    if (value < 0.0f) {
        do value += 1.0f; while (value < 0.0f);
    } else if (value >= 1.0f) {
        do value -= 1.0f; while (value >= 1.0f);
    }
    float pos = (end - first) * value;
    unsigned frame;
    float fraction;
    unsigned *index = &frame;
    float *weight = &fraction;
    *index = (int)pos;
    *weight = pos - *index;
    *index += first;
    for (unsigned i = 0; i < count; ++i) {
        Byte *operand = targets[i];
        WRITE_FLOAT(operand, fraction);
        WRITE_FRAME(operand + 5, frame);
    }
}

void PhaseTrack::rebase(int delta) {
    relocate(targets, count, delta);
}

void PhaseTrack::reset() {
    value = initial;
    for (unsigned i = 0; i < count; ++i) {
        WRITE_FLOAT(targets[i], value);
    }
}

void PhaseTrack::advance(float step) {
    if (step == 0.0f) return;
    value += speed * step;
    if (value < 0.0f) {
        do value += 1.0f; while (value < 0.0f);
    } else if (value >= 1.0f) {
        do value -= 1.0f; while (value >= 1.0f);
    }
    for (unsigned i = 0; i < count; ++i) {
        WRITE_FLOAT(targets[i], value);
    }
}

#undef WRITE_FRAME
#undef WRITE_FLOAT

void TrackList::rebase(int delta) {
    relocate(tracks, count, delta);
    for (unsigned i = 0; i < count; ++i) {
        switch (*(unsigned short *)tracks[i]) {
        case 1: case 2: case 3: case 4:
            if (tracks[i]) ((AngleTrack *)tracks[i])->rebase(delta);
            break;
        case 5:
            if (tracks[i]) ((FrameTrack *)tracks[i])->rebase(delta);
            break;
        case 6:
            if (tracks[i]) ((BlendTrack *)tracks[i])->rebase(delta);
            break;
        case 7:
            if (tracks[i]) ((PhaseTrack *)tracks[i])->rebase(delta);
            break;
        }
    }
}

void TrackList::reset() {
    for (unsigned i = 0; i < count; ++i) {
        switch (*(unsigned short *)tracks[i]) {
        case 1: case 2: case 3: case 4:
            if (tracks[i]) ((AngleTrack *)tracks[i])->reset();
            break;
        case 5:
            if (tracks[i]) ((FrameTrack *)tracks[i])->reset();
            break;
        case 6:
            if (tracks[i]) ((BlendTrack *)tracks[i])->reset();
            break;
        case 7:
            if (tracks[i]) ((PhaseTrack *)tracks[i])->reset();
            break;
        }
    }
}

void TrackList::advance(float step) {
    for (unsigned i = 0; i < count; ++i) {
        switch (*(unsigned short *)tracks[i]) {
        case 1: case 2: case 3: case 4:
            if (tracks[i]) ((AngleTrack *)tracks[i])->advance(step);
            break;
        case 5:
            if (tracks[i]) ((FrameTrack *)tracks[i])->advance(step);
            break;
        case 6:
            if (tracks[i]) ((BlendTrack *)tracks[i])->advance(step);
            break;
        case 7:
            if (tracks[i]) ((PhaseTrack *)tracks[i])->advance(step);
            break;
        }
    }
}

} // namespace ModelTracks
