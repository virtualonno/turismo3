#ifndef CORE_GRAPHICS_PGL_H
#define CORE_GRAPHICS_PGL_H

#include <eestruct.h>
#include "core/graphics/display_list.h"
#include "gt3/edition.h"

/* Polyphony graphics library (PGL): a C-linkage immediate-mode API whose
   state lives in scratchpad RAM. */
struct PglMipBase {
    unsigned long base0 : 14, width0 : 6;
    unsigned long base1 : 14, width1 : 6;
    unsigned long base2 : 14, width2 : 6;
    unsigned long reserved : 4;
};

struct PglTexture {
    union { unsigned long tex0; sceGsTex0 image; };
    union { unsigned long tex1; sceGsTex1 filter; };
    union { unsigned long miptbp1; PglMipBase levels123; };
    union { unsigned long miptbp2; PglMipBase levels456; };
    union { unsigned long clamp; sceGsClamp region; };

    /* Japan uses the extent itself; subsequent builds use the last texel. */
#if GT3_TEX_CLAMP_LAST_TEXEL
    enum { clampAdjustment = 1 };
#else
    enum { clampAdjustment = 0 };
#endif
};

struct TexTable;
struct PglMaterial;

/* What pglEnable and pglDisable switch. They also set 14 and 16, which nothing reads. */
enum PglCapability {
    PGL_PATH3 = 1, PGL_TEXTURE = 2, PGL_DESTINATION_ALPHA_TEST = 3, PGL_ALPHA_TEST = 4,
    PGL_DEPTH_TEST = 5, PGL_BLEND = 6, PGL_DITHER = 7, PGL_FOG = 8, PGL_ANTIALIAS = 9,
    PGL_TEXTURE_GEN = 10, PGL_COLOR_GEN = 11, PGL_COLOR_CLAMP = 12, PGL_COLOR_MATERIAL = 13,
    PGL_CULL_FACE = 15, PGL_CLIP = 17, PGL_NORMAL_SCALE = 18, PGL_TEXTURE_MATRIX = 19,
    PGL_TEXTURE_TRANSFORM = 20, PGL_LIGHTING = 100, PGL_LIGHT0 = 101
};

/* The matrix that pglMatrixMode lets later matrix calls change. */
enum PglMatrixMode { PGL_MODELVIEW = 0, PGL_PROJECTION = 1, PGL_TEXCOORD = 2 };

/* Comparisons of the alpha and depth tests, in GS order. Depth grows toward the
   eye in the GS, so the depth test swaps less for greater. */
enum PglComparison {
    PGL_NEVER = 0, PGL_ALWAYS = 1, PGL_LESS = 2, PGL_LEQUAL = 3, PGL_EQUAL = 4,
    PGL_GEQUAL = 5, PGL_GREATER = 6, PGL_NOTEQUAL = 7
};

/* What a pixel that fails the alpha test still writes. */
enum PglAlphaFailure { PGL_KEEP = 0, PGL_COLOR_ONLY = 1, PGL_DEPTH_ONLY = 2, PGL_RGB_ONLY = 3 };

/* Blend equations of pglAlphaFunc, as the GS ALPHA register encodes them. S and D
   are the source and destination colors, As and Ad their alphas, F the fixed factor. */
enum PglBlendEquation {
    PGL_BLEND_SUBTRACT = 0x42,        /* D - S * As */
    PGL_BLEND_ALPHA = 0x44,           /* S * As + D * (1 - As) */
    PGL_BLEND_ADD = 0x48,             /* S * As + D */
    PGL_BLEND_ADD_DESTINATION = 0x58, /* S * Ad + D */
    PGL_BLEND_SUBTRACT_FIXED = 0x62,  /* D - S * F */
    PGL_BLEND_FIXED = 0x64,           /* S * F + D * (1 - F) */
    PGL_BLEND_ADD_FIXED = 0x68,       /* S * F + D */
    PGL_BLEND_SOURCE = 0x88,          /* S * As */
    PGL_BLEND_SOURCE_FIXED = 0xa8,    /* S * F */
    PGL_BLEND_DESTINATION_FIXED = 0xa9 /* D * F */
};

/* What pglTexParameter sets: a field of TEX0, TEX1 or CLAMP, then of TEXA. */
enum PglTextureParameter {
    PGL_TEXTURE_ALPHA = 0,      /* 1 takes alpha from the texture as well */
    PGL_TEXTURE_FUNCTION = 1,
    PGL_MIN_FILTER = 2, PGL_MAG_FILTER = 3,
    PGL_WRAP_U = 4, PGL_WRAP_V = 5,
    PGL_LOD_METHOD = 6, PGL_MAX_LEVEL = 7, PGL_LOD_BIAS = 8, PGL_LOD_SHIFT = 9,
    PGL_ALPHA_EXPANSION0 = 11, PGL_ALPHA_EXPANSION1 = 12, PGL_BLACK_EXPANSION = 13
};
enum PglTextureFunction { PGL_MODULATE = 0, PGL_DECAL = 1 };
enum PglTextureFilter { PGL_NEAREST = 0, PGL_LINEAR = 1 };
enum PglTextureWrap { PGL_REPEAT = 0, PGL_CLAMP = 1, PGL_REGION_CLAMP = 2, PGL_REGION_REPEAT = 3 };
/* The axis that a texture region bounds. */
enum PglTextureAxis { PGL_AXIS_U = 0, PGL_AXIS_V = 1 };

/* Properties of lights and materials. */
enum PglLightProperty {
    PGL_AMBIENT = 0, PGL_DIFFUSE = 1, PGL_AMBIENT_AND_DIFFUSE = 2, PGL_EMISSION = 3,
    PGL_SPECULAR = 4, PGL_SPOT_DIRECTION = 5, PGL_SPOT_EXPONENT = 6, PGL_SPOT_CUTOFF = 7,
    PGL_CONSTANT_ATTENUATION = 8, PGL_LINEAR_ATTENUATION = 9, PGL_QUADRATIC_ATTENUATION = 10,
    PGL_SHININESS = 11, PGL_POSITION = 13
};
/* What pglSetAmbient sets for the lighting as a whole. */
enum PglLightModel { PGL_GLOBAL_AMBIENT = 0, PGL_LOCAL_VIEWER = 1, PGL_VIEWER_POSITION = 3 };

/* The faces that pglSetDrawMode culls, or whose material a call sets, and the winding
   that pglSetReadMode takes for a front face. A mirrored view reverses it. */
enum PglFace { PGL_FRONT = 1, PGL_BACK = 2, PGL_FRONT_AND_BACK = 3 };
enum PglWinding { PGL_NORMAL_WINDING = 0, PGL_MIRRORED_WINDING = 1 };

/* The part of the frame that pglField draws: all of it, one field at half height,
   or all of it shifted for the field on screen. */
enum PglFieldMode {
    PGL_FULL_FRAME = 0, PGL_CURRENT_FIELD = 1, PGL_OTHER_FIELD = 2, PGL_UPPER_FIELD = 3,
    PGL_LOWER_FIELD = 4, PGL_SHIFTED_FRAME = 9
};

/* How pglBlendBuffers combines the image, in the draw buffer, with the accumulation
   buffer that pglReadBuffer selects. */
enum PglAccumMode {
    PGL_ACCUM_ADD = 0,       /* adds the image times the factor, which may be negative */
    PGL_ACCUM_LOAD = 1,      /* stores the image times the factor */
    PGL_ACCUM_OFFSET = 2,    /* adds the factor to every color */
    PGL_ACCUM_MULTIPLY = 3,
    PGL_ACCUM_RETURN = 4,    /* replaces the image, times the factor */
    PGL_ACCUM_BLEND = 5,     /* moves toward the image by the factor */
    PGL_ACCUM_BLEND_ALPHA = 6, /* moves toward the image by its own alpha */
    /* Filter the lines of an interlaced image, which starts on either field. */
    PGL_ACCUM_FILTER_FIELDS = 7, PGL_ACCUM_FILTER_FIELDS_REVERSED = 8
};

/* The palette that pglClutLoad loads: as many colors as the texture has or a fixed
   number, from the texture's own entry or from the first one. */
enum PglClutLoad {
    PGL_CLUT_TEXTURE = 1, PGL_CLUT_16 = 2, PGL_CLUT_FIRST_16 = 3, PGL_CLUT_256 = 4,
    PGL_CLUT_FIRST_256 = 5
};

/* The scan lines that pglDrawMode leaves untouched. */
enum PglLineMask {
    PGL_MASK_NONE = 0, PGL_MASK_CURRENT_FIELD = 1, PGL_MASK_OTHER_FIELD = 2,
    PGL_MASK_EVEN_LINES = 3, PGL_MASK_ODD_LINES = 4
};

/* The buffers that setHudDrawMode clears. */
enum PglClearBits { PGL_CLEAR_COLOR = 0x1, PGL_CLEAR_DEPTH = 0x2, PGL_CLEAR_ACCUM = 0x4 };

/* What a pass into another render target changes in pglPushAttrib. */
enum PglAttributeBits {
    PGL_TARGET_BITS = 0x887
};

/* The two rendering paths: display lists go through VIF1 and images through the GIF. */
enum PglRenderPath { PGL_LIST_PATH = 0, PGL_IMAGE_PATH = 1 };

/* What a fence does when its path reaches it. */
enum PglFenceAction {
    PGL_FENCE_WAIT = 0x10000,   /* stops until the other path signals */
    PGL_FENCE_SIGNAL = 0x20000, /* lets the other path pass its next wait */
    PGL_FENCE_JOIN = 0x40000    /* holds the list path until the image path arrives */
};

extern "C" {
TexTable *pgluRemapTextures(TexTable *table, unsigned int base);
void pgluLoadTextures(TexTable *table);
void pgluLoadTexturesDirect(TexTable *table);
void pglTextureInit(PglTexture *texture);
void pglTextureImage(PglTexture *texture, int level, unsigned int base, int format, int stride);
void pglTextureSize(PglTexture *texture, int width, int height);
void pglTextureParameter(PglTexture *texture, int parameter, int value);
void pglTextureRegion(PglTexture *texture, int axis, int min, int max);
int pglImageSize(int format, int width, int height, int *stride);
void pglBindTexture(PglTexture *texture);
void pgluCallTstrip(PglDisplayList *list);
void __pglFlushVertices(void);
int pglInFrame(void);
void pglDisplayEnable(int enable);
void pglDisplayRect(int x, int y, int width, int height);
void pglDisplayBuffer(int base, int format, int width, int height);
void pglEnable(int mode);
void pglDisable(int mode);
/* Selects the path that receives commands and returns the previous one. */
int pglPath(int path);
unsigned int *pglFence(int mask);
void pglReadBuffer(unsigned int base, int format, int width, int height);
void pglDrawBuffer(unsigned int base, int format, int width, int height);
void pglDepthBuffer(unsigned int base, unsigned int format);
void pglBlendFunc(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha);
void pglAlphaFunc(int func, float ref);
void pglDepthMask(unsigned char enable);
void pglField(int fieldMode);
void pglScissor(int x, int y, int width, int height);
void pglClearColor(unsigned int color);
void pglTexImage(int level, unsigned int base, int format, int stride);
void pglTexSize(int width, int height);
void pglTexEnv(int mode);
void pglTexParameter(int parameter, int value);
void pglTexRegion(int axis, int min, int max);
void pglTexFlush(void);
void pglWritePixels(int base, int format, int stride, int x, int y, int width, int height, const void *pixels);
void pglWritePixelsDirect(int base, int format, int stride, int x, int y, int width, int height, const void *pixels);
void pglReadPixels(int base, int format, int stride, int x, int y, int width, int height, void *pixels);
void pglMatrixMode(int mode);
void pglOrtho(float left, float right, float bottom, float top, float nearPlane, float farPlane);
void pglPushAttrib(int mask);
void pglPopAttrib(void);
/* Skips scan lines, by parity or by the field on screen. */
void pglDrawMode(int mode);
void pglFillRect(int x, int y, int width, int height);
void pglTexRect(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1);
int pglGetDrawMode(void);
void pglSetDrawMode(int mode);
void setHudWriteMask(unsigned int mask);
int pglGetField(void);
void pglGetDrawBuffer(int *base, int *format, int *width, int *height);
void pglGetScissor(int *x, int *y, int *width, int *height);
unsigned int pglPackColor(float red, float green, float blue, float alpha, float scale);
void pglColor(unsigned int color);
void pglColor4f(float red, float green, float blue, float alpha);

/* Selects the depth comparison. */
void setHudBlend(int func);
/* Both select the alpha comparison; full alpha is 1 in the first and 128 in the second. */
void setHudBlendAmount(int func, float reference);
void setModelBlendFactors(int func, int reference);
/* Selects what a pixel that fails the alpha comparison still writes. */
void setModelBlendMode(int failure);
/* Moves later geometry toward the eye. */
void setModelDepthOffset(float offset);

void pglLightParameter(int light, int property, const float *value);
void pglResetLighting(void);
void pglResetDraw(void);
/* The plane and tint of the lighting program that colors a model by its position. */
void pglSetPlane(float x, float y, float z, float w);
void pglSetTint(float red, float green, float blue, float alpha);
/* What VU1 does to the color of a projected or reflected texture: it scales the color and
   adds the bias. A projected one then fades as a whole. */
enum PglModelFactor { PGL_MODEL_FADE = 0, PGL_MODEL_SCALE = 2, PGL_MODEL_BIAS = 3 };
void pglSetModelScale(int factor, const float *value);
void setModelFactor(int factor, float value);

/* Strips drawn between the first two calls share one batch. */
void beginHudStrips(void);
void endHudStrips(void);
void pglDrawLine(const float *start, const float *end);
/* The depth of the two-dimensional shapes that follow. */
void pglSetVertexDepth(float depth);
void pglTexRectf(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1);
void pglTexRecti(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1);
/* Receives the state code of each display list block that names one. */
void pgluSetStripMode(int callback);
void pgluSetTarget(unsigned int base, int width, int height);
}
/* The state code of a model's blocks selects a texture in its low nine bits and a
   material in the next seven: an entry of the tables, or the alternate choice. */
void applyStripState(int state);
void useStripTexture(PglTexture *texture);
void useStripMaterial(PglMaterial *material);
PglTexture *getAlternateTextures(void);
void selectAlternateMaterial(int index);
void selectAlternateTexture(int index);
void setSceneFogRange(float start, float end);

/* Texture set header. The GS base and extent are in 256-byte blocks. */
struct TexTable {
    unsigned char header[16];
    unsigned short base, blocks;
    unsigned short entryCount, transferCount;
    PglTexture *entries;

    void bind(int index) { pglBindTexture(&entries[index]); }
};

#endif
