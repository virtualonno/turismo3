#include "ps2_hw.h"
#include "loader/display_state.h"
#include <eekernel.h>
#include <eeregs.h>
#include <float.h>
#include <libgraph.h>
#include <libpc.h>
#include <string.h>

namespace Display {

static unsigned char initialized = 0;
static float matrixStack[64][4][4] = {{{0.0f}}};
extern float (*matrixTop)[4][4];
volatile unsigned int *dmaChannels[3] = {D0_CHCR, D1_CHCR, D2_CHCR};
Controller controller __attribute__((section(".bss"))) = {};

int vblankHandler(int cause);
int vif1Handler(int cause);
int gsHandler(int cause);
int dmaInterruptHandler(int channel);

static inline unsigned int toDmaAddress(const Context *ctx, const void *ptr) {
    unsigned int address = 0;
    if (ptr)
        address = ((unsigned int)ptr & 0x0fffffffU) | ctx->addrMask;
    return address;
}

void resetPaths() {
    *VIF0_FBRST = 1;
    *VIF1_FBRST = 1;
    // Reset both vector units through FBRST.
    vu0_reset_both_units();
    *GIF_CTRL = 1;
    *GIF_MODE = 4;
    *VIF0_ERR = 6;
    *VIF1_ERR = 6;
}

// Point the VU0 cursor vi10 at a quadword address and store vf28-vf31 there.
#define STORE_MATRIX(address) VU0_STORE_CURRENT_SLOT(address)

// Set up the VU0 matrices and the state shared by every drawing mode.
void Context::initTransform() {
    loadDisplayIdentity();
    VU0_CTC2_NI_VI(16, 11);
    VU0_CTC2_NI_VI(80, 12);
    VU0_CTC2_NI_VI(96, 13);
    STORE_MATRIX(4);
    STORE_MATRIX(8);
    STORE_MATRIX(12);
    clipLimits[0] = FLT_MAX;
    clipLimits[1] = FLT_MAX;
    clipLimits[2] = FLT_MAX;
    halfScale[0] = 0.5f;
    unitScale[0] = 1.0f;
    unitScale[1] = 1.0f;
    fogNear = 0.0f;
    fogFar = 1.0f;
    clipLimits[3] = FLT_MAX;
    colorLimit = 255.0f;
    halfScale[1] = 0.5f;
    matrixDirty = 1;
    depthValid = 0;
    matrixMode = 0;
    matrixTop = matrixStack;
}

float (*matrixTop)[4][4] = 0;

// Seed the first light and the global ambient colour.
void Context::initLights() {
    memset(lights, 0, sizeof(lights));
    lights[0].ambient[3] = 1.0f;
    lights[0].diffuse[0] = 1.0f;
    lights[0].diffuse[1] = 1.0f;
    lights[0].diffuse[2] = 1.0f;
    lights[0].diffuse[3] = 1.0f;
    lights[0].specular[0] = 1.0f;
    lights[0].specular[1] = 1.0f;
    lights[0].specular[2] = 1.0f;
    lights[0].specular[3] = 1.0f;
    lights[0].position[2] = 1.0f;
    lights[0].constant = 1.0f;
    lights[0].scale = 1.0f;
    lights[0].direction[2] = -1.0f;
    lights[0].cutoff = 180.0f;
    lights[0].exponent = 0.0f;
    float exponent = lights[0].exponent;
    lights[0].packedExponent = packExponent(exponent);
    globalAmbient[3] = 1.0f;
    lightModel[2] = lightModel[1] = lightModel[0] = exponent;
    lightModel[3] = 1.0f;
    globalAmbient[2] = globalAmbient[1] = globalAmbient[0] = 0.2f;
    lightDirty = 7;
    lightCount = 2;
}

// Seed the front material. Colour tracking starts off, aimed at its ambient and
// diffuse colours.
void Context::initMaterials() {
    memset(materials, 0, sizeof(materials));
    materials[0].ambient.rgba[3] = 1.0f;
    materials[0].diffuse.rgba[3] = 1.0f;
    materials[0].specular.rgba[3] = 1.0f;
    materials[0].emission.rgba[3] = 1.0f;
    materials[0].ambient.rgba[2] = materials[0].ambient.rgba[1] = materials[0].ambient.rgba[0] = 0.2f;
    materials[0].diffuse.rgba[2] = materials[0].diffuse.rgba[1] = materials[0].diffuse.rgba[0] = 0.8f;
    materials[0].packedShininess = packExponent(0.0f);
    materialScale[1][2] = materialScale[1][1] = materialScale[1][0] =
        materialScale[0][3] = materialScale[0][2] = materialScale[0][1] = materialScale[0][0] = 1.0f;
    materialBias[3] = materialBias[2] = materialBias[1] = materialBias[0] = 0.0f;
    materialScale[1][3] = 1.0f;
    colorProperty = 2;
    colorFace = 1;
    colorMaterial = 0;
}

void Context::initDraw() {
    TextureAlpha *texa = (TextureAlpha *)&common[7];
    texa->alpha0 = 0;
    texa->alpha1 = 0x80;
    texa->expandBlack = 0;
    dirty |= 0x000000801e801e80ULL;
    draw[10] = 0x8000ULL << 19;
    draw[9] = 0x60ULL;
    draw[8] = 0x2000000001300000ULL;
    draw[12] = 0;
    draw[7] = 0;
    draw[11] = 0;
}

void Context::init() {
    memset(this, 0, sizeof(*this));
    uncached = 0;
    common[0] |= 1;
    common[5] |= 1;
    draw[3] &= ~(1ULL << 32);
    dirty = allRegisters;
    primitive = 8;
    color = 0xffffffffU;
    scaledColor = 0x80808080U;
    depthBias = 0.0f;
    depthScale = 1.0f;
    normal[0] = 0.0f;
    normal[1] = 0.0f;
    normal[2] = 1.0f;
    normal[3] = 0.0f;
    fogMode = 2;
    fogSubMode = 0;
    fogExtended = 1;
    fogEnabled = 0;
    program = 830;
    initDraw();
    initTransform();
    initLights();
    initMaterials();
}

void init(int mode) {
    init(1, SCE_GS_INTERLACE, mode, SCE_GS_FRAME);
}

// Set the GS interrupt mask, keeping the copy that the handlers restore.
#define SET_INTERRUPT_MASK(mask)                \
    do {                                        \
        controller.imr = (mask);                \
        *(Register *)GS_IMR = controller.imr;   \
    } while (0)

void init(unsigned char reset, int interlace, int mode, int frame) {
    Controller &state = controller;
    Context *ctx = DISPLAY_CONTEXT;
    if (initialized == 1)
        return;

    memset(&state, 0, sizeof(state));
    setMode(interlace, mode, frame);
    if (reset) {
        loader::prepareExec();
        sceGsResetGraph(0, interlace, mode, frame);
    } else {
        *GS_CSR = 0x100;
    }
    state.revision = (*GS_CSR >> 16) & 0xff;
    SET_INTERRUPT_MASK(~0x200LL);
    *GS_CSR = 2;
    setScreenSize(640, 448);
    setWindow(0, 0, 640, 448);
    resetPaths();
    initDma();
    decodeMicrocode(microcode, sizeof(microcode));
    state.vblankCallback = 0;
    state.vblankHandler = AddIntcHandler(INTC_VBLANK_S, vblankHandler, 0);
    state.handlers[1] = AddIntcHandler(INTC_VIF1, vif1Handler, 0);
    state.handlers[2] = AddIntcHandler(INTC_GS, gsHandler, 0);
    EnableIntc(INTC_VBLANK_S);
    EnableIntc(INTC_VIF1);
    EnableIntc(INTC_GS);
    ctx->init();
    uploadMicrocode(0, 0, sizeof(vu0Microcode), vu0Microcode);
    uploadMicrocode(1, 0, sizeof(microcode), microcode);
    scePcStart(SCE_PC_CTE | 0x0003783e, 0, 0);
    initialized = 1;
}

void initContext() {
    DISPLAY_CONTEXT->init();
}

void initTransformContext() {
    DISPLAY_CONTEXT->initTransform();
}

void initLightingContext() {
    DISPLAY_CONTEXT->initLights();
    DISPLAY_CONTEXT->initMaterials();
}

void initDrawContext() {
    DISPLAY_CONTEXT->initDraw();
}

void shutdown() {
    if (!initialized)
        return;

    endDma();
    DisableIntc(INTC_GS);
    DisableIntc(INTC_VIF1);
    DisableIntc(INTC_VBLANK_S);
    RemoveIntcHandler(INTC_GS, controller.handlers[2]);
    RemoveIntcHandler(INTC_VIF1, controller.handlers[1]);
    RemoveIntcHandler(INTC_VBLANK_S, controller.vblankHandler);
    SET_INTERRUPT_MASK(0xffffffffULL);
    scePcStop();
    initialized = 0;
}

void changeMode(int interlace, int mode, int frame) {
    Controller &state = controller;
    if (state.interlace != interlace || state.mode != mode || state.frame != frame) {
        setMode(interlace, mode, frame);
        state.updateDisplay();
        resetGraph();
    }
}

void setMode(int interlace, int mode, int frame) {
    controller.interlace = interlace;
    controller.mode = mode;
    controller.frame = frame;
    if (interlace == SCE_GS_INTERLACE) {
        if (frame == SCE_GS_FRAME)
            controller.smode2 = 3;
        else
            controller.smode2 = 1;
    } else
        controller.smode2 = 2;
}

void resetGraph() {
    sceGsResetGraph(5, controller.interlace, controller.mode, controller.frame);
}

void Controller::updateDisplay() {
    int maxHeight = mode == SCE_GS_NTSC ? 448 : 512;
    int dy = mode == SCE_GS_NTSC ? 25 : 36;
    int x = offsetX, y = offsetY;
    int w = width, dh = height;
    int magh = (screenWidth + 2559) / screenWidth;
    int magv = maxHeight / screenHeight;
    if (interlace == SCE_GS_INTERLACE) {
        dy <<= 1;
        dh <<= 1;
    }
    if (!frame)
        dh >>= 1;
    int dx = 652 + x * magh;
    int dw = magh * w;
    int totalH = magv * dh;
    controller.display = ((Register)(dx & 0xffff) |
                          ((Register)((dy + y) & 0xfff) << 12) |
                          ((Register)(magh - 1) << 23) |
                          ((Register)(magv - 1) << 27) |
                          ((Register)(dw - 1) << 32) |
                          ((Register)(totalH - 1) << 44));
    controller.pmode = 0x66;
    controller.background = 0;
}

void setWindow(int x, int y, int width, int height) {
    controller.x = x;
    controller.y = y;
    controller.width = width;
    controller.height = height;
    controller.updateDisplay();
}

void setScreenSize(int width, int height) {
    controller.screenWidth = width;
    controller.screenHeight = height;
    controller.updateDisplay();
}

void setDisplayBuffer(int base, int psm, int width, int height) {
    Register dispfb = ((Register)((unsigned int)base >> 11) |
                       ((Register)((width >> 6) & 0x3f) << 9) |
                       ((Register)(psm & 0xf) << 15) |
                       ((Register)(controller.x & 0x7ff) << 32) |
                       ((Register)(controller.y & 0x7ff) << 43));
    controller.dispfb = dispfb;
    *(volatile Register *)GS_PMODE = controller.pmode;
    *(volatile Register *)GS_SMODE2 = controller.smode2;
    *(volatile Register *)GS_DISPFB2 = controller.dispfb;
    *(volatile Register *)GS_DISPLAY2 = controller.display;
    *(volatile Register *)GS_BGCOLOR = controller.background;
    EE_SYNC_L();
}

void initChannel(int channel, int chcr) {
    volatile unsigned int *regs = dmaChannels[channel];
    regs[0x00 / 4] = chcr;
    regs[0x10 / 4] = 0;
    regs[0x30 / 4] = 0;
    regs[0x40 / 4] = 0;
    regs[0x50 / 4] = 0;
    regs[0x80 / 4] = 0;
    controller.channel[channel].pending = 0;
    controller.channel[channel].busy = 0;
    SemaParam param;
    param.initCount = 1;
    param.maxCount = 1;
    controller.channel[channel].semaphore = CreateSema(&param);
}

void initDma() {
    Controller &state = controller;
    initChannel(0, 0x40);
    initChannel(1, 0xc0);
    initChannel(2, 0x80);
    *D_STAT &= 0x00070007U;
    *D_PCR &= 0x7ff8fff8U;
    *D_CTRL |= 1;
    EE_SYNC_L();
    state.dmaHandler[0] = AddDmacHandler(0, dmaInterruptHandler, 0);
    state.dmaHandler[1] = AddDmacHandler(1, dmaInterruptHandler, 0);
    state.dmaHandler[2] = AddDmacHandler(2, dmaInterruptHandler, 0);
    EnableDmac(0);
    EnableDmac(1);
    EnableDmac(2);
}

void endDma() {
    DisableDmac(0);
    DisableDmac(1);
    DisableDmac(2);
    RemoveDmacHandler(0, controller.dmaHandler[0]);
    RemoveDmacHandler(1, controller.dmaHandler[1]);
    RemoveDmacHandler(2, controller.dmaHandler[2]);
    DeleteSema(controller.channel[0].semaphore);
    DeleteSema(controller.channel[1].semaphore);
    DeleteSema(controller.channel[2].semaphore);
}

void lockChannel(int channel) {
    WaitSema(controller.channel[channel].semaphore);
}

void unlockChannel(int channel) {
    SignalSema(controller.channel[channel].semaphore);
}

int syncDma(int channel) {
    Controller &state = controller;
    int tries = 120;
    int result = 0;
    if (!state.channel[channel].pending)
        return 0;

    int tid = GetThreadId();
    WaitNode node;
    node.threadId = tid;
    DIntr();
    node.next = state.channel[channel].waiters;
    state.channel[channel].waiters = &node;
    EIntr();

    while (state.channel[channel].pending) {
        if (--tries < 0) {
            controller.channel[channel].pending = 0;
            controller.channel[channel].waiters = 0;
            volatile unsigned int *regs = dmaChannels[channel];
            while (regs[0] & 0x100)
                regs[0] &= ~0x100;
            result = -1;
            break;
        }
        SleepThread();
    }

    DIntr();
    WaitNode *prev = 0;
    WaitNode *cur = state.channel[channel].waiters;
    while (cur) {
        if (cur == &node) {
            if (prev)
                prev->next = node.next;
            else
                state.channel[channel].waiters = node.next;
            break;
        }
        prev = cur;
        cur = cur->next;
    }
    EIntr();
    CancelWakeupThread(tid);
    return result;
}

void sendDma(int channel, const void *data, int qwc) {
    volatile unsigned int *regs = dmaChannels[channel];
    syncDma(channel);
    controller.channel[channel].pending = 1;
    regs[0x20 / 4] = qwc;
    unsigned int addr = (unsigned int)data;
    unsigned int spr = addr & 0x70000000U;
    addr &= 0x0fffffffU;
    if (spr == 0x70000000U)
        addr |= 0x80000000U;
    regs[0x10 / 4] = addr;
    regs[0x00 / 4] = (regs[0x00 / 4] & ~0x10fU) | 0x101U;
    ee_sync();
}

void submitPacket(Packet *packet) {
    Controller &state = controller;
    Context *ctx = DISPLAY_CONTEXT;
    if (!packet) {
        packet = ctx->currentPacket;
        if (!packet)
            return;
    }
    lockChannel(1);
    lockChannel(2);
    syncDma(1);
    syncDma(2);
    state.gifCount = 0;
    state.d2Count = 0;
    state.d2Pending = 0;
    state.vif1Count = 0;
    if (packet->tail[0])
        sendDmaChain(1, packet->tail[0]);
    if (packet->tail[1])
        sendDmaChain(2, packet->tail[1]);
    unlockChannel(1);
    unlockChannel(2);
}

void uploadMicrocode(int channel, int vuAddr, int size, const void *data) {
    unsigned int tags[64];
    unsigned int addr = (unsigned int)data;
    unsigned int spr = addr & 0x70000000U;
    addr &= 0x0fffffffU;
    if (spr == 0x70000000U)
        addr |= 0x80000000U;

    // MPG counts 64-bit instructions; a zero count encodes 256.
    const unsigned long *code = (const unsigned long *)addr;
    int remaining = ((size + 15) >> 4) << 1;
    unsigned int *p = tags;
    while (remaining) {
        int chunk = remaining < 257 ? remaining : 256;
        p[0] = 0x30000000U | (chunk >> 1);
        p[1] = (unsigned int)code & 0x0fffffffU;
        p[2] = 0x10000000U;
        p[3] = 0x4a000000U | ((chunk & 0xff) << 16) | vuAddr;
        code += chunk;
        vuAddr += chunk;
        remaining -= chunk;
        p += 4;
    }
    p[0] = 0x70000000U;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    EE_SYNC_L();
    FlushCache(0);
    lockChannel(channel);
    sendDmaChain(channel, tags);
    syncDma(channel);
    unlockChannel(channel);
}

void disable(int capability) {
    Context *ctx = DISPLAY_CONTEXT;
    switch (capability) {
    case 0:
        break;
    case 1:
        if (ctx->inPacket || ctx->inContext)
            addSignalTag(1);
        ctx->lockBuffer = 1;
        break;
    case 4:
        ctx->draw[6] &= ~1ULL;
        ctx->dirty |= 0x400040;
        break;
    case 3:
        ctx->draw[6] &= ~0x4000ULL;
        ctx->dirty |= 0x400040;
        break;
    case 5:
        ctx->depthEnabled = 0;
        ((sceGsTest *)&ctx->draw[6])->ZTST = 1;
        ((sceGsZbuf *)&ctx->draw[3])->ZMSK = 1;
        ((sceGsTest *)&ctx->draw[6])->ZTE = 1;
        ctx->dirty |= 0x480048;
        break;
    case 6: ctx->primitive &= ~0x40; break;
    case 8: ctx->primitive &= ~0x20; break;
    case 9: ctx->primitive &= ~0x80; break;
    case 2: ctx->primitive &= ~0x10; break;
    case 7:
        ctx->common[2] &= ~1ULL;
        ctx->dirty |= 1ULL << 34;
        break;
    case 10: ctx->texCoordGeneration = 0; break;
    case 11: ctx->colorGeneration = 0; break;
    case 12:
        ctx->common[0] &= ~1ULL;
        ctx->dirty |= 1ULL << 32;
        break;
    case 13: ctx->colorMaterial = 0; break;
    case 100: ctx->lightDirty &= ~0x80; break;
    case 101: case 102: case 103: case 104:
    case 105: case 106: case 107: case 108:
        ctx->lights[capability - 101].enabled = 0;
        ctx->lightDirty |= 1;
        break;
    case 14: ctx->option14 = 0; break;
    case 15:
        ctx->fogEnabled = 0;
        ctx->updateFog();
        break;
    case 17:
        ctx->fogExtended = 0;
        ctx->updateFog();
        break;
    case 16: ctx->option16 = 0; break;
    case 19: ctx->textureMatrix = 0; break;
    case 18:
        ctx->normalScale = 0;
        ctx->matrixDirty = 1;
        break;
    case 20: ctx->option20 = 0; break;
    }
}

void addSignalTag(unsigned char id) {
    Context *ctx;
    setDrawBuffer(0);
    ctx = DISPLAY_CONTEXT;
    flushRegisters();
    unsigned int *tag = (unsigned int *)ctx->cursor;
    ctx->cursor = (unsigned char *)(tag + 4);
    tag[0] = 0x10000000U;
    tag[1] = 0;
    tag[2] = 0x11000000U;
    tag[3] = 0x06000000U | (id << 15);
}

void setPacketBuffer(void *buffer, int size) {
    Context *ctx = DISPLAY_CONTEXT;
    ctx->bufferBase = buffer;
    ctx->bufferSize = size;
    ctx->cursor = (unsigned char *)toDmaAddress(ctx, buffer);
    ctx->end = (unsigned char *)toDmaAddress(ctx, (unsigned char *)buffer + size);
    if (ctx->uncached) {
        EE_SYNC_L();
        FlushCache(0);
    }
}

unsigned char *packetCursor() {
    return DISPLAY_CONTEXT->cursor;
}

int available() {
    Context *ctx = DISPLAY_CONTEXT;
    return ctx->end - ctx->cursor;
}

Packet *beginPacket() {
    Context *ctx = DISPLAY_CONTEXT;
    if (ctx->inPacket)
        return 0;

    unsigned int *p = (unsigned int *)ctx->cursor;
    ctx->currentPacket = (Packet *)p;
    p += 4;
    ctx->currentPacket->tail[1] = p;
    ctx->head[1] = p;
    p += 4;
    p[0] = 0x10000001U;
    p[1] = 0;
    p[2] = 0x03000000U;
    p[3] = 0x020001b3U;
    p[4] = 0x01000404U;
    p[5] = 0x05000000U;
    p[6] = 0x20000000U;
    p[7] = 0xc0c0c0c0U;
    ctx->currentPacket->tail[0] = p;
    ctx->cursor = (unsigned char *)(p + 8);
    ctx->dirty = allRegisters;
    ctx->head[0] = 0;
    ctx->activePath = 0;
    ctx->savedEnabled[0] = 0x000003ff00001fffULL;
    ctx->enabled = 0x000003ff00001fffULL;
    ctx->savedEnabled[1] = 0;
    ctx->stripTag = 0xc0c0c0c0U;
    ctx->matrixDirty = 1;
    ctx->inPacket = 1;
    ctx->depthValid = 0;
    ctx->halfHeight = 0;
    ctx->interlaced = 0;
    ctx->vertexCount = 0;
    ctx->triangleCount = 0;
    ctx->stripCount = 0;
    return ctx->currentPacket;
}

void endPacket() {
    Context *ctx = DISPLAY_CONTEXT;
    if (ctx->inContext)
        closeContextPacket();
    if (!ctx->inPacket)
        return;

    unsigned int *a, *b;
    unsigned int *next;
    if (!ctx->activePath) {
        a = (unsigned int *)ctx->cursor;
        b = (unsigned int *)ctx->head[1];
        next = a;
    } else {
        b = (unsigned int *)ctx->cursor;
        a = (unsigned int *)ctx->head[0];
        next = b;
    }
    a[0] = 0x70000000U;
    a[1] = 0;
    a[2] = 0;
    a[3] = 0;
    b[0] = 0x70000000U;
    b[1] = 0;
    b[2] = 0;
    b[3] = 0;
    ctx->cursor = (unsigned char *)(next + 4);
    ctx->inPacket = 0;
    if (!ctx->uncached) {
        EE_SYNC_L();
        FlushCache(0);
    }
}

void closeContextPacket() {
    Context *ctx = DISPLAY_CONTEXT;
    if (!ctx->inContext)
        return;

    ctx->dirty = ctx->changed;
    ctx->currentList->registers = ctx->changed;
    unsigned int *a, *b;
    unsigned int *next = (unsigned int *)ctx->cursor;
    if (!ctx->activePath) {
        a = next;
        b = (unsigned int *)ctx->head[1];
    } else {
        a = (unsigned int *)ctx->head[0];
        b = next;
    }
    a[0] = 0x60000000U;
    a[1] = 0;
    a[2] = 0;
    a[3] = 0;
    b[0] = 0x60000000U;
    b[1] = 0;
    b[2] = 0;
    b[3] = 0;
    next += 4;
    ctx->cursor = (unsigned char *)next;
    ctx->inContext = 0;
    if (ctx->inPacket) {
        Packet *packet = ctx->currentPacket;
        ctx->head[0] = (void *)toDmaAddress(ctx, packet->head[0]);
        ctx->head[1] = (void *)toDmaAddress(ctx, packet->head[1]);
        unsigned int *tag = (unsigned int *)(!ctx->activePath ? ctx->head[0] : ctx->head[1]);
        tag[0] = 0x20000000U;
        tag[1] = (unsigned int)next & 0x0fffffffU;
        tag[2] = 0;
        tag[3] = 0;
    }
}

// Point the DMA tag that closed one chain at the place where it resumes.
static inline void linkChain(void *chain, const void *next) {
    unsigned int *tag = (unsigned int *)chain;
    tag[0] = 0x20000000U;
    tag[1] = (unsigned int)next & 0x0fffffffU;
    tag[2] = 0;
    tag[3] = 0;
}

int setDrawBuffer(int index) {
    Context *ctx = DISPLAY_CONTEXT;
    int previous = ctx->activePath;
    if (index == previous)
        return previous;
    if (ctx->lockBuffer && index == 1)
        return previous;
    if (!ctx->inPacket && !ctx->inContext) {
        ctx->activePath = index;
        return previous;
    }
    unsigned int *next = (unsigned int *)ctx->cursor;
    if (!ctx->activePath) {
        ctx->head[0] = next;
        next += 4;
        ctx->savedEnabled[0] = ctx->enabled;
        ctx->enabled = ctx->savedEnabled[1];
        linkChain(ctx->head[1], next);
    } else {
        ctx->head[1] = next;
        next += 4;
        ctx->savedEnabled[1] = ctx->enabled;
        ctx->enabled = ctx->savedEnabled[0];
        linkChain(ctx->head[0], next);
    }
    ctx->cursor = (unsigned char *)next;
    ctx->activePath = index;
    return previous;
}

// Drain the VIF1, VU1 and GIF paths against a single timeout.
void waitPacket() {
    int timeout = 0x1000000;
    syncDma(1);
    syncDma(2);
    while (*VIF1_STAT & 0x1f000003) {
        if (--timeout < 0)
            *VIF1_FBRST = 1;
    }
    unsigned int status;
    VU0_CFC2_STATUS(status);
    while (status & 0x100) {
        if (--timeout < 0) {
            VU0_CFC2_FBRST(status);
            status |= 0x200;
            VU0_CTC2_FBRST(status);
        }
        VU0_CFC2_STATUS(status);
    }
    while (*GIF_STAT & 0xc00) {
        if (--timeout < 0) {
            *GIF_CTRL = 1;
            *GIF_MODE = 4;
        }
    }
}

void waitVblank() {
    Controller &state = controller;
    int tid = GetThreadId();
    WaitNode node;
    node.threadId = tid;
    DIntr();
    node.next = state.vblankWaiters;
    state.vblankWaiters = &node;
    Register count = state.vblankCount;
    EIntr();

    while (count == state.vblankCount)
        SleepThread();

    DIntr();
    WaitNode *prev = 0;
    WaitNode *cur = state.vblankWaiters;
    while (cur) {
        if (cur == &node) {
            if (prev)
                prev->next = node.next;
            else
                state.vblankWaiters = node.next;
            break;
        }
        prev = cur;
        cur = cur->next;
    }
    EIntr();
    CancelWakeupThread(tid);
}

} // namespace Display

namespace pdistd {

// Wait until count blanks have passed since the previous call, or, given a
// negative count, only if that many have not passed yet. Returns how late the
// caller was and records the field being displayed.
int waitVBlank(int count) {
    Display::Controller &state = Display::controller;
    Display::Context *ctx = DISPLAY_CONTEXT;
    if (count == 0)
        return (int)state.vblankCount;

    int late;
    Display::Register last = state.lastVblank;
    if (count > 0) {
        while (state.vblankCount - last < (Display::Register)(count - 1))
            Display::waitVblank();
        Display::waitVblank();
        late = (int)(state.vblankCount - last);
    } else {
        last = state.lastVblank;
        Display::Register blanks = -count;
        if (state.vblankCount - last >= blanks) {
            late = 1;
        } else {
            while (state.vblankCount - last < blanks)
                Display::waitVblank();
            late = 0;
        }
    }
    state.lastVblank = state.vblankCount;
    if (state.interlace == 1)
        ctx->parity = state.currentField;
    else
        ctx->parity = 0;
    return late;
}

} // namespace pdistd

namespace Display {

void setFrameBuffer(int base, int format, int width, int height) {
    Context *ctx = DISPLAY_CONTEXT;
    int x = (2048 - (width >> 1)) << 4;
    int y = (2048 - (height >> 1)) << 4;
    ctx->frameBuffer.width = width;
    ctx->frameBuffer.height = height;
    ctx->frameBuffer.origin.fields.x = x;
    ctx->frameBuffer.origin.fields.y = y;
    ctx->frameBuffer.limit.fields.x = x + (width << 4);
    ctx->frameBuffer.limit.fields.y = y + (height << 4);
    ctx->frameBuffer.base = (unsigned int)base >> 6;
    ctx->frameBuffer.stride = (width + 63) >> 6;
    ctx->frameBuffer.format = format;
    ctx->target.frame.base = (unsigned int)base >> 11;
    ctx->target.frame.stride = (width + 63) >> 6;
    ctx->target.frame.format = format;
    ctx->target.offset.x = x;
    ctx->target.offset.y = y;
    ctx->dirty |= 0x30003;
    ctx->halfHeight = 0;
    setScissor(0, 0, width, height);
}

void setScissor(int x, int y, int width, int height) {
    Context *ctx = DISPLAY_CONTEXT;
    if (ctx->halfHeight) {
        y >>= 1;
        height >>= 1;
    }
    ctx->scissorX = x;
    ctx->scissorY = y;
    ctx->scissorW = width;
    ctx->scissorH = height;
    ctx->updateScissor();
}

void Context::updateScissor() {
    int x = scissorX, y = scissorY;
    int width = scissorW, height = scissorH;
    sceGsScissor &scissor = *(sceGsScissor *)&draw[4];
    scissor.SCAX0 = x;
    scissor.SCAY0 = y;
    scissor.SCAX1 = x + width - 1;
    scissor.SCAY1 = y + height - 1;
    dirty |= 0x00100010ULL;
    viewportScaleX = width * 0.5f;
    viewportScaleY = -height * 0.5f;
    // The GS frame origin is in sixteenths of a pixel.
    viewportOffsetX = (frameBuffer.origin.fields.x + x * 16 + width * 8) * 0.0625f;
    viewportOffsetY = (frameBuffer.origin.fields.y + y * 16 + height * 8) * 0.0625f;
    depthValid = 0;
}

void setClearColor(int color) { DISPLAY_CONTEXT->clearColor = color; }

// Reserve a DIRECT transfer of qwc quadwords; an empty transfer leaves no tag.
static inline RegisterWrite *appendGifPacket(Context *ctx, int qwc) {
    unsigned int *tag = (unsigned int *)ctx->cursor;
    if (qwc) {
        tag[0] = 0x10000000U | qwc;
        tag[1] = 0;
        tag[2] = 0x11000000U;
        tag[3] = 0x50000000U | qwc;
        ctx->cursor = (unsigned char *)((RegisterWrite *)tag + (qwc + 1));
    }
    return (RegisterWrite *)(tag + 4);
}

struct SpriteVertex {
    unsigned int position, depth;
};

#define SET_VERTEX(out, xy, z) do { \
        SpriteVertex *p = (out); \
        p->position = (xy); \
        p->depth = (z); \
    } while (0)

// A sprite's two corners share one quadword.
#define PUT_SPRITE(cursor, from, to, z) do { \
        SpriteVertex *first = (SpriteVertex *)(cursor); \
        SpriteVertex *second = first + 1; \
        SET_VERTEX(first, from, z); \
        SET_VERTEX(second, to, z); \
        (cursor)++; \
    } while (0)

// Cover the buffer with sprites 64 pixels wide.
void Context::fillBuffer(Register test, unsigned int color, unsigned int depth, const FrameBuffer *buffer) {
    unsigned int *tag = (unsigned int *)cursor;
    RegisterWrite *packet = (RegisterWrite *)(tag + 4);
    RegisterWrite *out = packet;
    unsigned int start = (unsigned int)out;
    GIF_SET64(out++, 0x1000000000000004ULL, 14);
    GIF_SET64(out++, test, 0x47);
    GIF_SET64(out++, (draw[3] & ~(1ULL << 32)) | ((Register)depthMask << 32), 0x4e);
    GIF_SET64(out++, 6, 0);
    GIF_SET32(out++, color, 0x3f800000, 1);
    unsigned int left = buffer->origin.packed;
    unsigned int right = (buffer->origin.fields.x + 1024) | (buffer->limit.fields.y << 16);
    RegisterWrite *list = out++;
    unsigned int limit = buffer->limit.fields.x;
    do {
        PUT_SPRITE(out, left, right, depth);
        left += 1024;
        right += 1024;
    } while ((unsigned short)left < limit);
    unsigned int qwc = ((unsigned int)out - start) >> 4;
    if (qwc) {
        tag[0] = 0x10000000U | qwc;
        tag[1] = 0;
        tag[2] = 0x11000000U;
        tag[3] = 0x50000000U | qwc;
        cursor = (unsigned char *)((RegisterWrite *)tag + (qwc + 1));
    }
    int strips = (((unsigned int)out - (unsigned int)list) >> 4) - 1;
    GIF_SET64(list, (Register)(unsigned int)(strips | 0x8000) | (0x9000ULL << 46), 0x5d);
    dirty |= 0x48;
}

void clear(int mask) {
    Context *ctx = DISPLAY_CONTEXT;
    if (!mask)
        return;
    flushRegisters();
    if (mask & 3) {
        int depth = (int)(ctx->clearDepth * ctx->depthLimit);
        Register test;
        if ((mask & 1) == 0)
            test = 0x32001;
        else
            test = (mask & 2) ? 0x30000 : 0;
        ctx->fillBuffer(test, ctx->clearColor, depth, &ctx->frameBuffer);
    }
    if (mask & 4) {
        ctx->targetAuxBuffer();
        ctx->fillBuffer(0, ctx->clearAux, 0, &ctx->auxBuffer);
    }
}

// Redirect drawing to the auxiliary buffer, scaling the scissor to its size.
void Context::targetAuxBuffer() {
    Register frame = (auxBuffer.format << 24) | (auxBuffer.stride << 16) | (auxBuffer.base >> 5);
    int x0 = (int)((draw[4] >> 0) & 0x7ff) * auxBuffer.width / frameBuffer.width;
    int x1 = ((int)((draw[4] >> 16) & 0x7ff) + 1) * auxBuffer.width / frameBuffer.width - 1;
    int y0 = (int)((draw[4] >> 32) & 0x7ff) * auxBuffer.height / frameBuffer.height;
    int y1 = ((int)((draw[4] >> 48) & 0x7ff) + 1) * auxBuffer.height / frameBuffer.height - 1;
    unsigned int *tag = (unsigned int *)cursor;
    tag[0] = 0x10000000U | 4;
    tag[1] = 0;
    tag[2] = 0x11000000U;
    tag[3] = 0x50000000U | 4;
    cursor = (unsigned char *)(tag + 5 * 4);
    RegisterWrite *out = (RegisterWrite *)tag + 1;
    GIF_SET64(out++, 0x1000000000008003ULL, 14);
    GIF_SET64(out++, frame, 0x4c);
    GIF_SET32(out++, (x1 << 16) | x0, (y1 << 16) | y0, 0x40);
    GIF_SET32(out, auxBuffer.origin.fields.x, auxBuffer.origin.fields.y, 0x18);
    dirty |= 0x13;
}

int buildTextureUpload(void *packet, const void *target, int x, int y, int width, int height) {
    union Destination {
        unsigned int bits;
        struct {
            unsigned short base;
            unsigned char width, psm;
        } fields;
    };
    const Destination *buffer = (const Destination *)target;
    RegisterWrite *cursor = (RegisterWrite *)packet;
    int qwc = width * height;

    switch (buffer->fields.psm) {
    case 0:
        qwc = (qwc * 4 + 15) >> 4;
        break;
    case 1:
        qwc = (qwc * 3 + 15) >> 4;
        break;
    case 2:
    case 10:
        qwc = (qwc * 2 + 15) >> 4;
        break;
    case 0x13:
    case 0x1b:
        qwc = (qwc + 15) >> 4;
        break;
    case 0x14:
    case 0x24:
    case 0x2c:
        qwc = (qwc + 31) >> 5;
        break;
    }

    GIF_SET64(cursor++, 0x1000000000000004ULL, 14);  /* packed A+D */
    GIF_SET32(cursor++, 0, buffer->bits, 0x50);     /* BITBLTBUF */
    GIF_SET32(cursor++, 0, ((unsigned int)y << 16) | x, 0x51);    /* TRXPOS */
    GIF_SET32(cursor++, width, height, 0x52);       /* TRXREG */
    GIF_SET64(cursor++, 0, 0x53);                   /* TRXDIR */
    GIF_SET64(cursor, (qwc | 0x8000) | (2ULL << 58), 0); /* IMAGE, EOP */

    return qwc;
}

} // namespace Display

// Pack a non-negative exponent as fixed point, with its highest bit in the upper half.
int packExponent(float value) {
    float step = 64.0f;
    int fixed = 0, highest = 0;
    int i, fraction, reversed;
    for (i = 10; i >= 0; --i) {
        fixed <<= 1;
        if (value >= step) {
            value -= step;
            fixed |= 1;
            if (highest < i)
                highest = i;
        }
        step *= 0.5f;
    }
    // The four fraction bits are kept in reverse order above the integer part.
    fraction = fixed & 15;
    fixed >>= 4;
    reversed = 0;
    for (i = 0; i < 4; ++i) {
        reversed <<= 1;
        reversed |= (fraction >> i) & 1;
    }
    fixed |= reversed << 6;
    return fixed | (highest << 16);
}

// Raise base to a packed fixed-point exponent.
float raiseToPacked(int exponent, float base) {
    float result = 1.0f;
    float power = base;
    float root = base;
    int highest, i;
    EE_SQRT_S_SELF(root);
    highest = exponent >> 16;
    for (i = highest - 4; i >= 0; --i) {
        if (exponent & 1)
            result *= power;
        power *= power;
        exponent >>= 1;
    }
    exponent >>= 9 - highest;
    for (i = 4; i >= 0; --i) {
        if (exponent & 1)
            result *= root;
        exponent >>= 1;
        EE_SQRT_S_SELF(root);
    }
    return result;
}

namespace Display {

struct SpriteCorner {
    Register uv;
    unsigned int position, depth;
};

struct SpritePacket {
    Register tag, registers;
    Register prim;
    unsigned int color, q;
    SpriteCorner corner[2];
};

// The packet pointer is evaluated once, ahead of both stores.
#define SET_SPRITE_TAG(packet, value, regs) do { \
        SpritePacket *p = (packet); \
        p->tag = (value); \
        p->registers = (regs); \
    } while (0)

void drawSprite(int x0, int y0, int x1, int y1, int srcU0, int srcV0, int srcU1, int srcV1) {
    Context *ctx = DISPLAY_CONTEXT;
    int shift = ctx->halfHeight ? 3 : 4;
    x0 += ctx->scissorX;
    x0 <<= 4;
    y0 <<= shift;
    x1 += ctx->scissorX;
    x1 <<= 4;
    x0 += ctx->frameBuffer.origin.fields.x;
    y1 = (y1 << shift) + (ctx->scissorY << 4) + ctx->frameBuffer.origin.fields.y;
    y0 += ctx->scissorY << 4;
    y0 += ctx->frameBuffer.origin.fields.y;
    x1 += ctx->frameBuffer.origin.fields.x;
    Register uv0 = (Register)((srcV0 << 16) | (srcU0 & 0xffff));
    Register uv1 = (Register)((srcV1 << 16) | (srcU1 & 0xffff));
    unsigned int xy0 = (y0 << 16) | x0;
    unsigned int xy1 = (y1 << 16) | x1;
    flushRegisters();
    ctx = DISPLAY_CONTEXT;
    SpritePacket *sprite = (SpritePacket *)(ctx->cursor + 16);
    int prim = ctx->primitive | 0x116;
    int depth = ctx->spriteDepth;
    unsigned int color = ctx->scaledColor;
    // Both texel halves become sixteenths, sampled at the texel's center.
    uv0 <<= 4;
    uv1 <<= 4;
    uv0 += 0x80008;
    uv1 += 0x80008;
    appendGifPacket(ctx, 4);
    SET_SPRITE_TAG(sprite, 0x6400000000008001ULL, 0x43c310);
    sprite->prim = prim;
    sprite->color = color;
    sprite->q = 0x3f800000;
    sprite->corner[0].uv = uv0;
    sprite->corner[0].position = xy0;
    sprite->corner[0].depth = depth;
    sprite->corner[1].uv = uv1;
    sprite->corner[1].position = xy1;
    sprite->corner[1].depth = depth;
}

#undef SET_SPRITE_TAG

} // namespace Display
