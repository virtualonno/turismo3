#ifndef LOADER_DISPLAY_H
#define LOADER_DISPLAY_H

#include "gt3/edition.h"
#include <eetypes.h>
#include <libgraph.h>

namespace loader {
void prepareExec();
}

namespace Display {

#if GT3_PAL_VIDEO
enum { bootMode = SCE_GS_PAL };
#else
enum { bootMode = SCE_GS_NTSC };
#endif

typedef unsigned long long Register;

// One GIF packed A+D entry: GS value followed by the register address.
struct RegisterWrite {
    union {
        Register value;
        unsigned int word[2];
    };
    Register reg;
};

RegisterWrite *emitRegisterList(RegisterWrite *out, Register mask,
                                const unsigned char *regs, const Register *values);

struct WaitNode {
    WaitNode *next;
    int threadId;
};

struct Channel {
    volatile unsigned char busy, pending;
    unsigned short reserved;
    WaitNode *volatile waiters;
    int semaphore;
};

struct Packet {
    void *tail[2];
    void *head[2];
};

struct Controller {
    volatile Register vblankCount;
    volatile Register lastVblank;
    void (*vblankCallback)(int count);
    volatile unsigned char currentField;
    // Signals between the VIF1 and GIF chains: a path that takes one before it
    // is given goes negative and stays stalled until the other side signals.
    volatile signed char vif1Count;
    volatile signed char gifCount;
    volatile signed char d2Count;
    volatile signed char d2Pending;
    unsigned char pad19[3];
    Channel channel[3];
    WaitNode *volatile vblankWaiters;
    void *volatile vif1Tag;
    union {
        unsigned int state[4];
        volatile Register cycles[2];
    };
    Register pmode, smode2, dispfb, display, background, imr;
    unsigned short y, x;
    short offsetX, offsetY;
    unsigned short width, height, screenWidth, screenHeight;
    volatile unsigned char revision;
    unsigned char interlace, mode, frame;
    int reserved;
    int vblankHandler, dmaHandler[3];
    int handlers[4];

    void updateDisplay();
    void startVif1Path();
    void finishVif1Path();
};

struct Light {
    unsigned char pad00[8];
    unsigned char enabled;
    unsigned char pad09[3];
    int packedExponent;
    float ambient[4], diffuse[4];
    unsigned char pad30[0x10];
    float specular[4];
    unsigned char pad50[0x10];
    float position[4];
    unsigned char pad70[0x20];
    float direction[4];
    unsigned char pada0[0x1c];
    float cutoff, reserved, constant, exponent, scale;
};

union MaterialColor {
    float rgba[4];
    u_long128 packed;
};

struct Material {
    MaterialColor ambient, diffuse, specular, emission;
    float shininess;
    int reserved[2];
    int packedShininess;
};

// A buffer corner in GS sixteenths. The packets take both halves as one word.
union BufferCorner {
    unsigned int packed;
    struct {
        unsigned short x, y;
    } fields;
};

struct FrameBuffer {
    unsigned short base;
    unsigned char stride, format;
    int width, height;
    BufferCorner origin, limit;
};

// Unpacked views of FRAME and XYOFFSET.
struct FrameRegister {
    unsigned short base;
    unsigned char stride, format;
    unsigned int mask;
};

struct OffsetRegister {
    unsigned short x, pad02, y, pad06;
};

// GS TEXA: the alpha values used to expand 16- and 24-bit texels.
struct TextureAlpha {
    Register alpha0 : 8;
    Register : 7;
    Register expandBlack : 1;
    Register : 16;
    Register alpha1 : 8;
    Register : 24;
};

// A captured command list, with the registers it leaves changed.
struct CommandList {
    void *chain[2];
    Register registers;
};

struct Context {
    unsigned char matrixDirty, matrixMode, depthValid, activePath;
    unsigned short primitive;
    unsigned char texCoordGeneration, colorGeneration;
    // VU1 entry point for the current fog and culling options.
    int program;
    unsigned char pad0c[0xc];
    unsigned int stripTag;
    int textureOption;
    unsigned char lightDirty, lightCount, colorMaterial;
    volatile unsigned char halfHeight;
    unsigned char option14, fogExtended, fogEnabled, option16;
    unsigned char textureMatrix, normalScale, option20, pad2b[5];
    Register common[10];
    union {
        Register draw[13];
        struct {
            FrameRegister frame;
            OffsetRegister offset;
        } target;
    };
    Register dirty, changed, enabled;
    Register savedEnabled[2];
    void *bufferBase;
    int bufferSize;
    unsigned char *cursor;
    unsigned char *end;
    int uncached;
    unsigned int addrMask;
    void *head[2];
    Packet *currentPacket;
    CommandList *currentList;
    unsigned char pad138[0x14];
    int clearColor;
    int clearAux;
    float clearDepth, depthBias, depthScale, depthLimit;
    unsigned char pad164[8];
    int spriteDepth;
    FrameBuffer auxBuffer, frameBuffer;
    unsigned char pad198[0x14];
    int scissorX, scissorY, scissorW, scissorH;
    signed char parity;
    unsigned char interlaced;
    unsigned char inPacket;
    unsigned char inContext;
    unsigned char lockBuffer;
    unsigned char pad1c1[3];
    int fogMode;
    int fogSubMode;
    unsigned char pad1cc[4];
    unsigned char depthMask, depthEnabled;
    unsigned char pad1d2[2];
    float fogNear, fogFar;
    unsigned char pad1dc[0x104];
    Light lights[8];
    Material materials[2];
    float lightModel[4];
    unsigned char pada10[0x20];
    float globalAmbient[4];
    unsigned char pada40[0xb0];
    float materialScale[2][4];
    float materialBias[4];
    unsigned char padb20[0x20];
    float normal[4];
    unsigned char padb50[0x10];
    unsigned int color;
    unsigned int scaledColor;
    // The material property and face that follow the current color.
    unsigned int colorProperty;
    unsigned int colorFace;
    unsigned char padb70[4];
    int vertexCount, triangleCount, stripCount;
    float viewportScaleX;
    float viewportScaleY;
    unsigned char padb88[8];
    float viewportOffsetX;
    float viewportOffsetY;
    unsigned char padb98[4];
    float colorLimit;
    float clipLimits[4];
    float halfScale[2];
    float unitScale[2];

    void init();
    void initTransform();
    void initLights();
    void initMaterials();
    void initDraw();
    void setMaterial(int face, int property, u_long128 value);
    void updateScissor();
    void updateFog();
    void fillBuffer(Register test, unsigned int color, unsigned int depth, const FrameBuffer *buffer);
    void targetAuxBuffer();
    int flushDirtyRegisters(RegisterWrite *out);
};

// The drawing context occupies a fixed scratchpad address. Each use materializes
// that address in a register, so fields are reached by a short offset.
#define DISPLAY_CONTEXT ({ \
        Display::Context *context_; \
        __asm__("li %0, 0x70003000" : "=r"(context_)); \
        context_; \
    })

extern "C" void loadDisplayIdentity();
void init(int mode);
void init(unsigned char reset, int interlace, int mode, int frame);
void shutdown();
void changeMode(int interlace, int mode, int frame);
void setMode(int interlace, int mode, int frame);
void resetGraph();
void setWindow(int x, int y, int width, int height);
void setScreenSize(int width, int height);
void setDisplayBuffer(int base, int psm, int width, int height);
void resetPaths();
void uploadMicrocode(int channel, int vuAddr, int size, const void *data);
void initChannel(int channel, int chcr);
void initDma();
void endDma();
void lockChannel(int channel);
void unlockChannel(int channel);
int syncDma(int channel);
void sendDma(int channel, const void *data, int qwc);
void sendDmaChain(int channel, const void *tag);
void submitPacket(Packet *packet);
void addSignalTag(unsigned char id);
void setPacketBuffer(void *buffer, int size);
unsigned char *packetCursor();
Packet *beginPacket();
void endPacket();
void closeContextPacket();
void waitVblank();
void setScissor(int x, int y, int width, int height);
int setDrawBuffer(int index);
void setFrameBuffer(int base, int format, int width, int height);
void clear(int mask);
void disable(int capability);
void drawSprite(int x0, int y0, int x1, int y1, int u0, int v0, int u1, int v1);
int field();
void applyColorMaterial(int face, int property, unsigned int color);
void setClearColor(int color);
void waitPacket();
int buildTextureUpload(void *packet, const void *target, int x, int y, int width, int height);
void flushAllRegisters();
void flushRegisters();
int available();
void setColor(float red, float green, float blue);
void setColor(unsigned int rgba);
unsigned int packColor(float red, float green, float blue, float alpha, float scale);

void decodeMicrocode(unsigned char *bytes, int size);

}

#endif
