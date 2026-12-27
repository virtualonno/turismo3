#include "core/graphics/flare.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_project.h"
#include "core/graphics/pgl_state.h"

static const unsigned int flareSampleTint[4] __attribute__((aligned(16))) = { 0xff, 0xff, 0xff, 0xff };
static const float flareOrigin[4] __attribute__((aligned(16))) = { 0.0f, 0.0f, 0.0f, 0.0f };

void initializeStrip(ReadbackStrip *strip, int sourceBase, int sourceWidth, int sourceHeight, int base, int height,
                     int targetBase, int targetWidth, int targetHeight, int texture0, int texture1, float scale) {
    strip->targetBase = targetBase;
    strip->targetWidth = targetWidth;
    strip->targetHeight = targetHeight;
    strip->position = 0;
    strip->scale = scale;
    strip->viewWidth = sourceWidth;
    strip->viewHeight = sourceHeight;
    strip->sourceBase = sourceBase;
    strip->sourceWidth = sourceWidth;
    strip->sourceHeight = sourceHeight;
    strip->base = base;
    strip->height = height;
    strip->textures[0] = texture0;
    strip->textures[1] = texture1;
    pglPushAttrib(PGL_TARGET_BITS);
    for (int i = 0; i < 16; ++i)
        strip->packets[i] = buildGlarePacket(strip, i + 2);
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(PGL_BLEND);
    pglTexParameter(PGL_MAG_FILTER, PGL_LINEAR);
    pglTexParameter(PGL_MIN_FILTER, PGL_LINEAR);
    pglTexParameter(PGL_TEXTURE_FUNCTION, PGL_MODULATE);
    pglDisable(PGL_DEPTH_TEST);
    pglDepthMask(0);
    pgluSetTarget(targetBase, targetWidth, targetHeight);
    pglColor4f(1.0f, 0.0f, 0.0f, 0.0f);
    pglFillRect(0, 0, 1, 1);
    pglDepthMask(1);
    pglEnable(PGL_DEPTH_TEST);
    pglPopAttrib();
}

/* Clears the depth-tested frame around a flare, draws a white disc or square, and
   averages what stays visible into the next sample. Returns zero off screen. */
int drawFlareSample(ReadbackStrip *strip, int image, float x, float y, float size,
                    float intensity) {
    int extent = (int)size;
    unsigned char round = image;
    float diameter = (float)extent;
    float radius = diameter * 0.5f;
    x = (float)(int)(x + 0.5f);
    y = (float)(int)(y + 0.5f);
    int top = (int)(y - radius);
    int left = (int)(x - radius);
    int right = left + extent;
    int bottom = (int)(top + diameter);
    if (right < 0 || left > strip->viewWidth || bottom < 0 || top > strip->viewHeight) return 0;
    right = right - left > 2 ? right : left + 2;
    bottom = bottom - top > 2 ? bottom : top + 2;
    pglBlendFunc(0, 0, 0, 1);
    pglDepthMask(0);
    pglColor(0);
    pglDisable(PGL_DEPTH_TEST);
    pglDisable(PGL_BLEND);
    pglFillRect(left, top, right + 2, bottom + 2);
    pglEnable(PGL_DEPTH_TEST);
    pglColor4f(1.0f, 1.0f, 1.0f, 2.0f);
    if (round) {
        fillFlareDisc(x, y, radius, strip->scale);
        /* A disc covers less than its square. */
        intensity *= 1.2732406f;
    } else {
        pglFillRect(left, top, right, bottom);
    }
    int maxX = strip->viewWidth - 1;
    int maxY = strip->viewHeight - 1;
    left = left > -1 ? left : 0;
    top = top > -1 ? top : 0;
    right = right > maxX ? maxX : right;
    bottom = bottom > maxY ? maxY : bottom;
    pglPushAttrib(PGL_TARGET_BITS);
    pglBlendFunc(0, 0, 0, 1);
    copyStripTarget(strip, left, top, right + 1, bottom + 1);
    reduceGlare(strip, right - left, bottom - top);
    pglBlendFunc(1, 1, 1, 1);
    storeStripSample(strip, intensity, right - left, bottom - top);
    pglPopAttrib();
    pglDepthMask(1);
    ++strip->position;
    return 1;
}

extern "C" void readDisplayStrip(ReadbackStrip *strip, void *pixels) {
    strip->pixels = (unsigned *)pixels;
    pglReadPixels(strip->base, 0, 64, 0, 0, 64, strip->height, pixels);
    strip->position = 0;
}

void drawSampledFlareList(ReadbackStrip *strip, const PglDisplayList *list, float r, float g, float b) {
    drawFlareList(strip, list, r, g, b, strip->pixels + (strip->position & ~3), strip->position & 3);
    ++strip->position;
}

void drawTintedFlareList(ReadbackStrip *strip, const PglDisplayList *list, float r, float g, float b, float alpha) {
    alpha *= 0.5f;
    drawFlareList(strip, list, r * alpha, g * alpha, b * alpha, flareSampleTint, 0);
}

int projectFlareOrigin(ReadbackStrip *strip, float intensity, float size) {
    float x, y;
    float depth = projectFlareVertex(reinterpret_cast<const SceneVector *>(flareOrigin), &x, &y);
    if (depth < -1.0f || depth > 1.0f) return 0;
    if (size < 2.0f) size = 2.0f;
    pglEnable(PGL_DEPTH_TEST);
    int pixels = (int)size;
    return drawFlareSample(strip, 0, x, y, size, intensity / (pixels * pixels));
}

int projectFlarePoint(FlareClass *flare, const SceneVector *point, float intensity, float size) {
    float x = (point->x * 0.5f + 0.5f) * flare->strip.sourceWidth;
    float y = (0.5f - point->y * 0.5f) * flare->strip.sourceHeight;
    float depth = point->z - 0.2f;
    if (depth < 0.0f) depth = 0.0f;
    pglSetVertexDepth(depth);
    if (size < 2.0f) size = 2.0f;
    int pixels = (int)size;
    return drawFlareSample(&flare->strip, 0, x, y, size, intensity / (pixels * pixels));
}

void drawFlareLayers(ReadbackStrip *strip, int flags, const SceneVector *position,
                     const PglDisplayList *list, float nearPlane, float r, float g, float b,
                     float alpha, float radius, float ringAlpha, float ringRadius) {
    int drawSource = flags & 1;
    float distance = -position->z;
    int ring = 0;
    if (ringAlpha > 0.0f && ringRadius > 0.0f && distance > 1.0f) ring = 1;
    float scale = (distance - nearPlane) / distance;
    int tinted = flags & 2;
    pglDepthMask(0);
    pglEnable(PGL_BLEND);
    pglAlphaFunc(PGL_BLEND_ADD, 0.0f);
    pglLoadIdentity();
    translateModel(position->x * scale, position->y * scale, position->z * scale);
    if (drawSource) {
        pglPushMatrix();
        scaleModel(radius, radius, radius);
        if (tinted) {
            pglEnable(PGL_DEPTH_TEST);
            drawTintedFlareList(strip, list, r, g, b, alpha);
        } else {
            pglDisable(PGL_DEPTH_TEST);
            drawSampledFlareList(strip, list, r * alpha, g * alpha, b * alpha);
        }
        pglPopMatrix();
    }
    if (ring) {
        scaleModel(ringRadius, ringRadius, ringRadius);
        pglEnable(PGL_DEPTH_TEST);
        drawTintedFlareList(strip, getRingList(), r, g, b, ringAlpha);
    }
    pglDepthMask(1);
}

void drawProjectedFlare(ReadbackStrip *strip, const SceneVector *position, const float *axes, float nearPlane,
                        float r, float g, float b, float alpha) {
    float matrix[16];
    pglPushMatrix();
    if (alpha > 0.0f) {
        pglDepthMask(0);
        pglEnable(PGL_BLEND);
        pglEnable(PGL_DEPTH_TEST);
        pglAlphaFunc(PGL_BLEND_ADD, 0.0f);
        float distance = -position->z;
        if (distance < 0.0f) return;
        float scale = (distance - nearPlane) / distance;
        matrix[0] = axes[0];
        matrix[1] = axes[1];
        matrix[2] = 0.0f;
        matrix[3] = 0.0f;
        matrix[4] = axes[2];
        matrix[5] = axes[3];
        matrix[6] = 0.0f;
        matrix[7] = 0.0f;
        matrix[8] = 0.0f;
        matrix[9] = 0.0f;
        matrix[10] = 1.0f;
        matrix[11] = 0.0f;
        matrix[12] = position->x * scale;
        matrix[13] = position->y * scale;
        matrix[14] = position->z * scale;
        matrix[15] = 1.0f;
        pglLoadMatrix(matrix);
        drawTintedFlareList(strip, getRingList(), r, g, b, alpha);
        pglDepthMask(1);
    }
    pglPopMatrix();
}

int projectFlareSource(FlareSource *source, SceneVector *position, float intensity, float size) {
    float x, y;
    int pixels = (int)size;
    pglPushMatrix();
    pglClearTranslation();
    float depth = projectFlareVertex(position, &x, &y);
    pglPopMatrix();
    if (depth < -1.0f || depth > 1.0f) return 0;
    setHudFade(0, 0);
    return drawFlareSample(&source->strip, 0, x, y, pixels, intensity / (pixels * pixels));
}

void drawFlareBillboard(ReadbackStrip *strip, const SceneVector *position, const PglDisplayList *list, float radius,
                        float r, float g, float b) {
    pglDepthMask(0);
    pglPushMatrix();
    pglClearTranslation();
    translateModel(position->x, position->y, position->z);
    pglClearRotation();
    pglAlphaFunc(PGL_BLEND_ADD, 0.0f);
    scaleModel(radius, radius, radius);
    pglDisable(PGL_DEPTH_TEST);
    drawSampledFlareList(strip, list, r, g, b);
    pglPopMatrix();
    pglDepthMask(1);
}

void finishFlareProjection(FlareClass *flare, const SceneVector *position, float r, float g, float b, float alpha,
                           float radius) {
    if (radius <= 0.0f) return;
    pglDepthMask(0);
    pglDisable(PGL_DEPTH_TEST);
    pglDisable(PGL_CULL_FACE);
    pglDisable(PGL_ALPHA_TEST);
    pglAlphaFunc(PGL_BLEND_ADD, 0.0f);
    pglPushMatrix();
    pglClearTranslation();
    translateModel(position->x, position->y, position->z);
    pglClearRotation();
    scaleModel(radius, radius, radius);
    drawTintedFlareList(&flare->strip, getRingList(), r, g, b, alpha);
    pglPopMatrix();
    pglDepthMask(1);
    pglEnable(PGL_CULL_FACE);
}
