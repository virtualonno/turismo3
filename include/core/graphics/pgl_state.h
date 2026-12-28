#ifndef CORE_GRAPHICS_PGL_STATE_H
#define CORE_GRAPHICS_PGL_STATE_H

#include <eetypes.h>
#include <eestruct.h>
#include <libgraph.h>
#include "core/graphics/pgl.h"

/* GS general-purpose register addresses written through A+D. A drawing register has
   one address for each of the two contexts. */
enum GsRegister {
    GS_REG_PRIM = 0x00, GS_REG_RGBAQ = 0x01, GS_REG_UV = 0x03, GS_REG_XYZF2 = 0x04, GS_REG_XYZ2 = 0x05,
    GS_REG_TEX0_1 = 0x06, GS_REG_TEX0_2 = 0x07, GS_REG_CLAMP_1 = 0x08, GS_REG_CLAMP_2 = 0x09,
    GS_REG_XYZF3 = 0x0c, GS_REG_XYZ3 = 0x0d, GS_REG_AD = 0x0e,
    GS_REG_TEX1_1 = 0x14, GS_REG_TEX1_2 = 0x15, GS_REG_TEX2_1 = 0x16, GS_REG_TEX2_2 = 0x17,
    GS_REG_XYOFFSET_1 = 0x18, GS_REG_XYOFFSET_2 = 0x19, GS_REG_PRMODECONT = 0x1a,
    GS_REG_TEXCLUT = 0x1c, GS_REG_SCANMSK = 0x22, GS_REG_MIPTBP1_1 = 0x34, GS_REG_MIPTBP1_2 = 0x35,
    GS_REG_MIPTBP2_1 = 0x36, GS_REG_MIPTBP2_2 = 0x37, GS_REG_TEXA = 0x3b, GS_REG_FOGCOL = 0x3d,
    GS_REG_TEXFLUSH = 0x3f, GS_REG_SCISSOR_1 = 0x40, GS_REG_SCISSOR_2 = 0x41, GS_REG_ALPHA_1 = 0x42,
    GS_REG_ALPHA_2 = 0x43, GS_REG_DIMX = 0x44, GS_REG_DTHE = 0x45, GS_REG_COLCLAMP = 0x46,
    GS_REG_TEST_1 = 0x47, GS_REG_TEST_2 = 0x48, GS_REG_PABE = 0x49, GS_REG_FBA_1 = 0x4a,
    GS_REG_FBA_2 = 0x4b, GS_REG_FRAME_1 = 0x4c, GS_REG_FRAME_2 = 0x4d, GS_REG_ZBUF_1 = 0x4e,
    GS_REG_ZBUF_2 = 0x4f, GS_REG_BITBLTBUF = 0x50, GS_REG_TRXPOS = 0x51, GS_REG_TRXREG = 0x52,
    GS_REG_TRXDIR = 0x53, GS_REG_FINISH = 0x61
};

/* PRIM register: the shape, then its shading, texture, fog, blend, antialias,
   texel-coordinate and second-context flags. */
enum {
    GS_PRIM_LINE = 1, GS_PRIM_TRIANGLE = 3, GS_PRIM_TRIANGLE_STRIP = 4, GS_PRIM_SPRITE = 6,
    GS_PRIM_IIP = 1 << 3, GS_PRIM_TME = 1 << 4, GS_PRIM_FGE = 1 << 5, GS_PRIM_ABE = 1 << 6,
    GS_PRIM_AA1 = 1 << 7, GS_PRIM_FST = 1 << 8, GS_PRIM_CTXT = 1 << 9
};

/* TEST register: the depth comparison that always passes. */
enum { GS_ZTST_ALWAYS = 1 };

/* Indexed texel formats. */
enum { GS_PSMT8 = 0x13, GS_PSMT4 = 0x14, GS_PSMT8H = 0x1b, GS_PSMT4HL = 0x24, GS_PSMT4HH = 0x2c };

/* One GIF packed A+D entry: GS value followed by the register address. */
struct PglRegisterWrite {
    union { unsigned long value; unsigned int word[2]; };
    unsigned long reg;
};

/* GS TEXA: the alpha values used to expand 16- and 24-bit texels. */
struct PglTextureAlpha {
    unsigned long alpha0 : 8, : 7, expandBlack : 1, : 16;
    unsigned long alpha1 : 8, : 24;
};

struct PglScanMask { unsigned long mask : 2, : 62; };

/* The first word of BITBLTBUF for one side of a transfer. */
union PglImageFormat {
    unsigned int bits;
    struct {
        unsigned short base;
        unsigned char stride, format;
    } fields;
};

/* One REGLIST entry for a corner of a sprite. */
struct PglSpriteVertex {
    unsigned int position, depth;
};

struct PglLight {
    void *next; /* the light enabled before this one */
    unsigned char nextPad[4];
    unsigned char enabled;
    signed char slot;
    int packedExponent;
    float ambient[4], diffuse[4], litDiffuse[4], specular[4], litSpecular[4];
    float position[4];
    /* The direction to the light, or its position when it has one, and the
       halfway vector, both in model space. */
    float modelPosition[4], halfVector[4], direction[4], modelDirection[4];
    float spotExponent;
    /* The address of a table of the falloff, or 0, and what scales a cosine to an index. */
    int spotTable;
    float spotTableScale;
    float cutoff, cosCutoff;
    /* The attenuation divides by constant + distance * (exponent + distance * scale). */
    float constant, exponent, scale;
};

struct PglMaterial {
    float ambient[4], diffuse[4], specular[4], emission[4];
    float shininess;
    /* A display list keeps flags here, whose bit 0 lets the inherited strip factors
       scale the colors. The state keeps the address of a table of the highlight, or 0. */
    union { int flags; unsigned char factorFlags; int shininessTable; };
    float shininessTableScale;
    int packedShininess;
};

/* The corner of a draw buffer inside the drawing area is also its offset. */
struct PglBuffer {
    PglImageFormat image;
    int width, height;
    union { unsigned short left, offsetX; };
    union { unsigned short top, offsetY; };
    unsigned short right, bottom;
};

/* A frame holds one DMA chain for each rendering path. While a list is being
   captured, resume keeps the tags that will link back into the frame. */
struct PglPacket {
    void *chain[2], *resume[2];
};

/* A captured command list, with the registers it leaves changed. */
struct PglList {
    void *chain[2];
    unsigned long registers;
};

/* The renderer keeps its current GS state and packet cursors in EE scratchpad.
   Register shadows follow the order of the dirty bits. */
struct PglState {
    unsigned char matrixDirty, matrixMode, depthValid, activePath;
    unsigned short primitive;
    unsigned char texCoordGeneration, colorGeneration;
    /* VU1 entry points: clipping and culling, then lighting. */
    int program, lightProgram;
    /* Added to the lighting entry point when a list scales its projection. */
    int lightProgramOffset;
    int lightProgramMode;
    /* The STMASK that VIF1 last received. */
    unsigned int stripTag;
    int textureOption;
    signed char lightDirty;
    unsigned char lightCount, colorMaterial;
    unsigned char halfHeight;
    unsigned char unusedCapA, fogExtended, fogEnabled, unusedCapB;
    unsigned char textureMatrix, normalScale, textureTransformEnabled;

    sceGsColclamp colclamp;
    unsigned long dimx;
    sceGsDthe dthe;
    unsigned char red, green, blue;
    unsigned long pabe;
    sceGsPrmodecont prmodecont;
    PglScanMask scanmsk;
    union { unsigned long texa; PglTextureAlpha textureAlpha; };
    unsigned long texclut, texflush;

    PglImageFormat frame;
    unsigned int frameMask;
    unsigned short offsetX;
    unsigned char offsetXPad[2];
    unsigned short offsetY;
    unsigned char offsetYPad[2];
    unsigned long fba;
    sceGsZbuf zbuf;
    sceGsScissor scissor;
    unsigned char blend, blendPad[3], fixedAlpha, fixedAlphaPad[3];
    sceGsTest test;
    union { unsigned long clamp; sceGsClamp region; };
    union { unsigned long tex2; sceGsTex0 clut; };
    union { unsigned long tex1; sceGsTex1 filter; };
    union { unsigned long tex0; sceGsTex0 image; };
    union { unsigned long miptbp1; PglMipBase lowLevels; };
    union { unsigned long miptbp2; PglMipBase highLevels; };

    unsigned long dirty, changed, enabled, savedEnabled[2];
    void *bufferBase;
    int bufferSize;
    unsigned int *packet;
    unsigned int limit;
    int uncached; /* a PglPacketAccess */
    unsigned int addressMode;
    void *head[2];
    PglPacket *currentPacket;
    PglList *currentList;
    /* Applications may generate vertex attributes; the first call, with no
       vertices, lets the texture generator load its matrices. */
    void (*texCoordCallback)(void *out, const float *vertices, const float *normals,
                             const float *texCoords, int count);
    void (*colorCallback)(void *out, const float *vertices, const float *normals,
                          const void *colors, int count);
    /* Called with the state code of each display list block that names one. */
    void (*blockCallback)(int state);
    unsigned int readTag[2];
    int clearColor, clearAccum;
    float clearDepth, nearDepth, farDepth, depthScale, depthBias, depthOffset;
    /* The high word of XYZF: a 24-bit depth below the fog coefficient. */
    unsigned int depthFog;
    PglBuffer readBuffer, drawBuffer;
    unsigned char drawBufferTail[20];
    int scissorX, scissorY, scissorWidth, scissorHeight;
    signed char field;
    unsigned char interlaced, inFrame;
    unsigned char inList, lockPath;
    signed char clutStorage;
    /* PglFace and PglWinding. */
    int drawMode;
    int readMode;
    unsigned int depthFunc;
    unsigned char depthMask, depthEnabled;
    float fogNear, fogFar;
    unsigned char fogTail[4];
    /* Light vectors in model space, one component to a row and one light slot
       to a column, then the colors those slots contribute. */
    float lightRows[3][4], lightAmbient[4], lightDiffuse[4][4];
    float halfRows[3][4], lightEye[4], lightSpecular[4][4];
    PglLight lights[8];
    PglMaterial materials[2];
    /* The viewer as given, then its place and direction in model space. */
    float lightModel[4], eyePosition[4], eyeDirection[4], globalAmbient[4];
    float plane[4];
    float tint[4];
    float colorScale, alphaScale;
    PglLight *activeLights;
    unsigned short activeLightCount;
    short lightSlotCount;
    float textureProjection[4][4], textureTransform[16];
    float materialScale[2][4], materialBias[4];
    float scale[3];
    unsigned char scaleTail[20];
    float normal[4];
    unsigned char normalTail[16];
    unsigned int color, scaledColor;
    int colorProperty, colorFace;
    float projectionScale;
    int vertexCount, triangleCount, stripCount;
    float viewportScale[4], viewportOffset[4], viewportMin[4], viewportMax[4];
};

/* The state sits at a fixed scratchpad address. */
#define pglContext() ({ \
        PglState *context_; \
        __asm__("li %0, 0x70003000" : "=r"(context_)); \
        context_; \
    })

/* Dirty bits of the register shadows. A drawing register has one bit in each half
   of the low word, for the two GS contexts. */
enum PglDirtyRegisters {
    DIRTY_FRAME = 0x10001, DIRTY_XYOFFSET = 0x20002, DIRTY_FBA = 0x40004,
    DIRTY_ZBUF = 0x80008, DIRTY_SCISSOR = 0x100010, DIRTY_ALPHA = 0x200020,
    DIRTY_TEST = 0x400040, DIRTY_CLAMP = 0x800080, DIRTY_TEX2 = 0x1000100,
    DIRTY_TEX1 = 0x2000200, DIRTY_TEX0 = 0x4000400, DIRTY_MIPTBP1 = 0x8000800,
    DIRTY_MIPTBP2 = 0x10001000
};
/* Those of one context alone. */
#define DIRTY_CONTEXT1(registers) ((registers) & 0x1fff)
#define DIRTY_CONTEXT2(registers) ((registers) & 0x1fff0000)
#define DIRTY_COLCLAMP (1L << 32)
#define DIRTY_DTHE (1L << 34)
#define DIRTY_FOGCOL (1L << 35)
#define DIRTY_PABE (1L << 36)
#define DIRTY_PRMODECONT (1L << 37)
#define DIRTY_SCANMSK (1L << 38)
#define DIRTY_TEXA (1L << 39)
#define DIRTY_TEXFLUSH (1L << 41)
#define PGL_ALL_REGISTERS 0x03ff1fff1fffL
/* The common registers and the first context, which is all that geometry sends. */
#define PGL_GEOMETRY_REGISTERS 0x000003ff00001fffL

/* Bits of PglState::lightDirty. The first three name what the next update has to
   derive again; it then notes what the lights and the material call for. */
enum PglLightState {
    LIGHT_LIST = 0x01, LIGHT_VECTORS = 0x02, LIGHT_COLORS = 0x04,
    LIGHT_STALE = LIGHT_LIST | LIGHT_VECTORS | LIGHT_COLORS,
    /* The material and an enabled light have a specular color, which a highlight needs
       from both; a light has a place. */
    LIGHT_SHINY_MATERIAL = 0x08, LIGHT_SPECULAR = 0x10, LIGHT_LOCAL = 0x20,
    LIGHT_HIGHLIGHTS = LIGHT_SHINY_MATERIAL | LIGHT_SPECULAR,
    LIGHT_LOCAL_VIEWER = 0x40, LIGHT_ENABLED = 0x80
};

/* Converts an exponent to its fixed-point VU1 form. */
int pglPackExponent(float value);

/* Shared texture/material tables and their last-bound cache entries. */
extern PglTexture *textureTable, *alternateTextures;
extern PglMaterial *materialTable, *alternateMaterials;
extern int alternateTextureIndex, alternateMaterialIndex;
extern int lastTexture, lastMaterial;

extern "C" {
/* Opens a frame and returns its packet, or null when one is already open. */
PglPacket *pglBeginFrame(void);
void pglEndFrame();
/* Records commands into a list that replayGraphCapture can call later. */
PglList *beginGraphCapture(void);
void endGraphCapture();
void replayGraphCapture(PglList *list);
void pglFillStrip(int x0, int y0, int x1, int y1);
void *pglAppendImagePacket(int qwc);
void pglSetTextureTransform(const float *matrix);
void pglDrawStripBody(float *vertices, void *normals, void *colors, void *texCoords, int count);
void pglSetLightVector(PglState *state, PglLight *light, int property, u_long128 value);
void pglSetLightScalar(PglState *state, PglLight *light, int property, float value);
int pglGetRGB();
/* The state set by pglDrawMode; pglGetDrawMode returns the culling mode. */
int pglGetDrawState();
void pglSetReadMode(int mode);
/* Stalls or releases path 3 (IMAGE transfers through the GIF). */
void pglMaskPath3(unsigned char mask);
/* Marks every register shadow for transfer. */
void pglInvalidateRegisters();
/* How the EE writes packets. */
enum PglPacketAccess { PGL_CACHED = 0, PGL_UNCACHED = 1, PGL_UNCACHED_ACCELERATED = 2 };
void pglUncachedPackets(unsigned int mode);
void pglSetPacketBuffer(void *buffer, int size);
void pglSubmitFrame(PglPacket *packet);
float *allocateHudVertices(int count);
void pglUpdateScissor(PglState *state);
void pglUpdateTextureAlpha(PglState *state);
void pglFillBuffer(PglState *state, unsigned long test, unsigned int color,
                   unsigned int depth, const PglBuffer *buffer);
void pglTargetAccum(PglState *state);
void pglScaleAccum(PglState *state, int blend, float value);
void pglAccumulate(PglState *state, const PglBuffer *target, const PglBuffer *source,
                   int blend, float value, int lineOffset, int texelOffset);
void pglAlignOffset(PglState *state);
PglRegisterWrite *pglAppendGIFPacket(int qwc);
int buildTransferPacket(void *packet, const PglImageFormat *image, int x, int y,
                        int width, int height);
int pglBuildReadPacket(void *packet, const PglImageFormat *image, int x, int y,
                       int width, int height);
void pglUpdateDepthRange(PglState *state);
void pglUpdateLightList(PglState *state);
void pglUpdateLightVectors(PglState *state);
void pglUpdateLightColors(PglState *state);
void pglUpdateFog(PglState *state);
/* Multiplies the current matrices again after a change. */
void pgluUpdateMatrix(PglState *state);
void pglSetVertexMask(PglState *state, unsigned int mask);
/* Each unpacks to the VU1 address in vifCode: the first the combined matrix and the
   viewport, the second the registers that have changed, which its program then sends. */
void pglEmitMatrixAndViewport(PglState *state, unsigned int vifCode);
void pglEmitDirtyRegisters(PglState *state, unsigned int vifCode);
/* Lights vertices on the EE and writes one color for each. */
void pglLightVertices(PglState *state, unsigned int *out, const float *vertices,
                      const float *normals, const unsigned int *colors, unsigned int count);
/* Returns the clip planes that exclude a homogeneous vertex. */
int pglClipCode(const float *vertex);
/* Draw a display list with program; the first also handles lighting and inherited state. */
void pglDrawList(PglDisplayList *list, int program);
void pglDrawSimpleList(PglDisplayList *list, int program);
/* Opens an unpack of count positions and returns where they go. */
float *pglReservePositions(int count);
/* Loads the CLUT that undoes the texel order of the GS. */
void pglLoadPaletteIndices(int base);
void pglUpdateTextureProjection(PglState *state);
void pglUpdateReflection(PglState *state);
/* Each uploads its lights to VU1 and selects the matching lighting program. */
void pglUploadDiffuseLights(PglState *state);
void pglUploadSpecularLight(PglState *state);
void pglUploadSpecularLights(PglState *state);
void pglUploadAllLights(PglState *state);
void pglUploadTextureProjection(PglState *state);
void pglUploadPlane(PglState *state);
void pglSetMaterial(PglState *state, int face, int property, u_long128 value);
/* Sends one color for a whole strip of count vertices. */
void pglUploadColor(PglState *state, int count, int scaled);
void pglApplyColorMaterial(int face, int property, unsigned int color);
void pglInitDraw(PglState *state);
void pglInitTransform(PglState *state);
void pglInitLights(PglState *state);
void pglInitMaterials(PglState *state);
void pglInitState(PglState *state);
int pglFlushDirtyRegisters(PglState *state, PglRegisterWrite *out);
PglRegisterWrite *pglEmitRegisters(PglRegisterWrite *out, unsigned long mask,
                                   const unsigned char *regs, const unsigned long *values);
}

#endif
