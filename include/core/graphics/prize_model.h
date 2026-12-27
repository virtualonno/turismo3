#ifndef CORE_GRAPHICS_PRIZE_MODEL_H
#define CORE_GRAPHICS_PRIZE_MODEL_H

#include "core/graphics/prize_matrix.h"
#include "gt3/edition.h"

typedef void (*PrizeBlend)(PrizeMatrix *, float, const PrizeMatrix &, float, const PrizeMatrix &);

struct PrizeModel {
    unsigned magic;
    PrizeModel *base;
    unsigned reservedWord;
    int count;
    float firstFrame, lastFrame, currentFrame, frameRate;
    unsigned short matrixCount;
    unsigned short reserved;
    PrizeMatrix *firstTable, *secondTable;
    struct ModelResource *resource;
    PrizeMatrix *matrices;
    unsigned short constantTables, reservedFlags;
    float width, height;

    void fixup();
    void reset(PrizeModelSetContext *context);
    void advance(PrizeModelSetContext *context);
    void present(PrizeModelSetContext *context);
#if GT3_PRIZE_MATRIX_BLEND
    void sample(PrizeModelSetContext *context, PrizeBlend blend);
#else
    void sample(PrizeModelSetContext *context);
#endif
    int applyMatrix(int index, float height, int vertical);
};

class Surface;
class PrizeDrawCallback {
public:
    virtual ~PrizeDrawCallback();
    virtual void beforeDraw() = 0;
    virtual void beforeLighting() = 0;
};

void configurePrizeLights(PrizeModel *model);
/* The parameters are a light's position and its diffuse, ambient and specular colors. */
extern "C" void applyPrizeLight(const float *params, int light);
void blendPrizeTransform(PrizeMatrix *out, float wa, const PrizeMatrix &a, float wb, const PrizeMatrix &b);

struct PrizeBase {
    PrizeModel *model;
    PrizeModelSetContext context;
    unsigned char active, visible, borrowed;

    PrizeBase();
    virtual void render();
    virtual ~PrizeBase();
    virtual void load(const char *, void *, unsigned, int)
        __asm__("loadPrizeData__FP9MiniPrizePCciii");
    virtual void release();
    void draw();
    void drawModel(PrizeDrawCallback *callback);
    void drawFiltered(Surface *target, float weight);
    void hide();
    void attach(PrizeModel *source);
    void reset();
    void show();
    static void setProjection(float x, float y);
    static void project(float x, float y, float z);
    void applyFirst();
    void applySecond();
    float fieldOfView() const;
    float height() const;
    float width() const;
    int count() const;
};

#endif
