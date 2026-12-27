#ifndef CORE_MENU_MEMORYCARD_ICON_MODEL_H
#define CORE_MENU_MEMORYCARD_ICON_MODEL_H

struct IconVector { float x, y, z; };
struct IconSourceVector { float x, y, z, w; };

enum IconModelError {
    ICON_MODEL_OK,
    ICON_MODEL_INVALID,
    ICON_MODEL_NO_MEMORY
};
struct IconLights {
    IconVector direction[3];
    IconVector color[3];
    IconVector ambient;
    IconLights(const IconSourceVector *, const IconSourceVector *, const IconSourceVector *);
};

// Each curve gives one shape's share of the blend over time.
struct IconCurveKey { float frame, value; };

struct IconAnimation {
    struct Curve {
        int shape;
        int count;
        IconCurveKey *keys;
    };

    int frameCount;
    float speed;
    float offset;
    int count;
    Curve *curves;

    IconAnimation() : curves(0) {}
    void sampleWeights(float time, int *weights) const;
};

// The decoded arrays follow the model in the same page, each on a 16-byte boundary.
struct IconModel {
    int references;
    int loaded;
    int shapeCount;
    bool shaded, textured;
    int vertexCount;
    short *positions, *texCoords;
    unsigned *colors;
    IconAnimation animation;
    short *texture;
    int heap;
    unsigned background[4];

    IconModel()
        : references(0), loaded(1), positions(0), texCoords(0), colors(0), texture(0), heap(0) {}
    static void *operator new(unsigned int, void *page) throw() { return page; }
};

extern "C" void drawIconModel(IconModel *, float, float, float, float, float, float, float, float, float);

struct IconRawNormalVertex {
    short nx, ny, nz, pad;
    short u, v;
    unsigned rgb;
};

#endif
