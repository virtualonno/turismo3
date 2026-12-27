#ifndef CORE_GRAPHICS_MODEL_TRACKS_H
#define CORE_GRAPHICS_MODEL_TRACKS_H

namespace ModelTracks {

typedef unsigned char Byte;

struct AngleTrack {
    unsigned short type, count;
    float speed, initial, value;
    Byte *targets[1];

    void rebase(int);
    void reset();
    void advance(float step);
};

struct FrameTrack {
    unsigned short type, count;
    float speed;
    unsigned short first, end;
    float initial, value;
    Byte *targets[1];

    void rebase(int);
    void reset();
    void advance(float step);
};

struct BlendTrack {
    unsigned short type, count;
    float speed;
    unsigned short first, end;
    float initial, value;
    Byte *targets[1];

    void rebase(int);
    void reset();
    void advance(float step);
};

struct PhaseTrack {
    unsigned short type, count;
    float speed, initial, value;
    Byte *targets[1];

    void rebase(int);
    void reset();
    void advance(float step);
};

struct TrackList {
    unsigned count;
    Byte *tracks[1];

    void rebase(int delta);
    void reset();
    void advance(float step);
};

} // namespace ModelTracks

#endif
