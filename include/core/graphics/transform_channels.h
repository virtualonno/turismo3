#ifndef CORE_GRAPHICS_TRANSFORM_CHANNELS_H
#define CORE_GRAPHICS_TRANSFORM_CHANNELS_H

struct TransformScene;

struct TransformDelta {
    float x, y, scale;

    void accumulate(const TransformDelta &delta);
};

struct TransformChannels {
    TransformDelta channels[5];

    TransformDelta &operator[](int index) { return channels[index]; }
    void reset();
    void accumulate(const TransformChannels &source);
};

struct TransformPoint {
    float x, y, z, distance;
};

/* A sound source beside the course. */
struct TransformSource {
    float x, y, z, gain;
};

/* Sources heard while a car is between the ends; level follows the number of cars there. */
struct TransformTrack {
    unsigned int count;
    unsigned int trackHeader[2];
    float level;
    TransformPoint ends[2];
    TransformSource sources[1];

    void evaluate(TransformDelta *out, TransformScene *scene, const float *origin,
                  const float *side, const float *velocity);
    void sample(void *target, int special);
};

struct TransformTracks {
    int count;
    TransformTrack *tracks[1];

    void relocate(int offset);
    void evaluate(TransformDelta *out, TransformScene *scene, const float *origin,
                  const float *side, const float *velocity);
    void sample(void *target, int special);
};

struct TransformTrackSet {
    unsigned magic;
    TransformTrackSet *base;
    unsigned header[3];
    TransformTracks *groups[5];

    void sample(void *target);
    void fixup();
    void evaluate(TransformChannels *out, TransformScene *scene, const float *origin,
                  const float *side, const float *velocity);
};

#endif
