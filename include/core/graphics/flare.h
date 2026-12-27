#ifndef CORE_GRAPHICS_FLARE_H
#define CORE_GRAPHICS_FLARE_H

#include "core/graphics/surface.h"

struct FlareElement;
struct PglDisplayList;

/* What the settings of a flare layer hold. */
enum FlareSetting {
    FLARE_RED, FLARE_GREEN, FLARE_BLUE,
    FLARE_RADIUS, /* of the light itself */
    FLARE_RING_RADIUS, FLARE_RING_ALPHA,
    FLARE_FACING_POWER, /* how sharply it fades as it turns away */
    /* The brightness is divided by constant + distance * linear + distance^2 * squared. */
    FLARE_CONSTANT, FLARE_LINEAR, FLARE_SQUARED,
    FLARE_RANGE,
    FLARE_TEST_INTENSITY /* of the disc that samples whether the light is hidden */
};

/* The look of one kind of flare, and the pulse of its brightness in cycles. */
struct FlareLayer {
    float settings[12];
    float rate;
    float phase;
};

/* Tests how much of each light is visible. Every test draws into the frame, shrinks the
   result to a pixel and adds it to a strip of samples, which are read back for the next
   frame to scale the flares by. */
struct ReadbackStrip {
    int base, height, position;
    int sourceBase, sourceWidth, sourceHeight;
    int viewWidth, viewHeight;
    int targetBase, targetWidth, targetHeight;
    int textures[2]; /* the texture tables that a list block names as 1 and 2 */
    float scale;     /* the height of a pixel relative to its width */
    unsigned *pixels;
    void *packets[16]; /* captured reductions of 2 to 17 pixels */
};

class FlareClass {
public:
    ReadbackStrip strip;
private:
    void *resources[4];
    Surface surfaces[2];
    unsigned char projection[8736 - 252];
    FlareLayer layers[8];
    float rgb[3];
    float parameters[4];
    const unsigned int *dispatch;
    friend void destroyFlare(FlareClass *, int);
public:
    void setLayer(int index, float red, float green, float blue, float radius, float ringRadius,
                  float ringAlpha, float facingPower, float constant, float linear, float squared,
                  float range, float testIntensity, float period);
    void addElement(const FlareElement *element);
    void advance(float delta);
    void configure(float r, float g, float b, float a, float x, float y, float z);
};

struct SceneVector {
    float x, y, z;
};

/* The part of a FlareClass that holds the sun or another single source. Mode 0 draws it
   as a textured square, 1 as rays and 2 as a disc. */
struct FlareSource {
    ReadbackStrip strip;
    unsigned char reserved[2564 - 124];
    SceneVector position;
    float parameters[4];
    int visible, mode;
};

/* The first two numbers are the intensity and size of the visibility test. */
void setFlareSource(FlareSource *source, const SceneVector *position, float testIntensity,
                    float testSize, float radius, float r, float g, float b);
void finishFlarePass(FlareClass *flare, const SceneVector *position, float r, float g,
                     float b, float alpha, float radius);

/* The shapes of a flare: a textured square and a model from the data, then a disc that
   fades to its rim and a star of rays, which are built at startup. */
PglDisplayList *getQuadList(void);
PglDisplayList *getTwelveVertexList(void);
PglDisplayList *getRingList(void);
PglDisplayList *getGeneratedList(void);
extern "C" void buildRingList(void);
extern "C" void buildGeneratedList(void);

/* These queue a visibility test, and return zero when the light lies off screen. */
int projectFlarePoint(FlareClass *flare, const SceneVector *point, float intensity, float size);
int projectFlareSource(FlareSource *source, SceneVector *position, float intensity, float size);

/* The steps of a visibility test. */
void *buildGlarePacket(ReadbackStrip *strip, int step);
float projectFlareVertex(const SceneVector *point, float *x, float *y);
void fillFlareDisc(float x, float y, float radius, float aspect);
void copyStripTarget(ReadbackStrip *strip, int x0, int y0, int x1, int y1);
void reduceGlare(ReadbackStrip *strip, int width, int height);
void storeStripSample(ReadbackStrip *strip, float intensity, int width, int height);
/* Reads the finished samples back and starts the strip again. */
extern "C" void readDisplayStrip(ReadbackStrip *strip, void *pixels);

/* Draws a list tinted by one of four samples, which lane selects. */
void drawFlareList(ReadbackStrip *strip, const PglDisplayList *list, float r, float g, float b,
                   const void *samples, int lane);
void drawProjectedFlare(ReadbackStrip *strip, const SceneVector *position, const float *axes,
                        float nearPlane, float r, float g, float b, float alpha);
void drawFlareBillboard(ReadbackStrip *strip, const SceneVector *position,
                        const PglDisplayList *list, float radius, float r, float g, float b);
/* Flag 1 draws the light inside its ring, and flag 2 ignores the visibility test. */
void drawFlareLayers(ReadbackStrip *strip, int flags, const SceneVector *position,
                     const PglDisplayList *list, float nearPlane, float r, float g, float b,
                     float alpha, float radius, float ringAlpha, float ringRadius);
void finishFlareProjection(FlareClass *flare, const SceneVector *position, float r, float g,
                           float b, float alpha, float radius);

#endif
