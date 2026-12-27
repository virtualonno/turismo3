#include "ee_hw.h"

#include "core/hud/race_display_types.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#define ROUND_METER_OWNER
#define GT3_DEFER_RACE_ONBOARD_SPEEDMETER_H
#include "core/hud/race_meter_base.h"

#pragma implementation "race_meter.h"
#include "core/hud/race_meter.h"
#include "core/hud/race_hud_types.h"
#include "core/hud/hud_texture.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/strip_builder.h"
#include "display_object_lifetime.h"
#include <float.h>

extern "C" void sinCosPair(float angle, float *sine, float *cosine);
extern "C" void setModelBlendFactors(int func, int reference);

HudTexEnv *lookupHudTexture(void *table, const char *name);
void drawSizedHudTexture(HudTexEnv *texture, float x, float y, float w, float h, int alignX, int alignY);
extern "C" void setGraphOffsetY(float);

float meterNeedleVertices[12] __attribute__((section(".rodata"))) = {
    1.0f,  0.01f, 0.0f,
    0.0f,  0.02f, 0.0f,
    1.0f, -0.01f, 0.0f,
    0.0f, -0.02f, 0.0f,
};

#if GT3_LARGE_DIAL_BUFFERS
static const float meterNeedleOffsets[8][2] __asm__("meterNeedleOffsets") = {
    {  0.5f,  0.0f },
    { -0.5f,  0.5f },
    {  0.5f,  0.0f },
    { -0.5f, -0.25f },
    {  0.5f,  0.0f },
    { -0.5f,  0.5f },
    {  0.5f,  0.0f },
    { -0.5f, -0.75f },
};
__asm__(".globl meterNeedleOffsets");
#endif

RaceMeterBase::RaceMeterBase() {
    this->maxValue = 1.0f;
    this->visible = 1;
    this->value = 0.0f;
}

RaceRoundMeterBase::RaceRoundMeterBase() {
#if GT3_LARGE_DIAL_BUFFERS
    this->lastValue = 3.4028234663852886e+38f;
#endif
    this->setCenter(0.5f, 0.5f);
    this->setNeedleSize(150.0f, 1.0f);
    this->maxValue = 1.0f;
    this->setAngleRange(65.0f, 295.0f);
    this->needleTail = -0.1f;
    this->needleTip = 0.95f;
    this->needleColor = 0x80ffffffU;
}

RaceRoundMeterBase::~RaceRoundMeterBase() {
}

void RaceRoundMeterBase::draw(void *ctx, int carIndex) {
    endDisplayPass(&hudFontDisplay);
    pglColor(this->needleColor);
    drawSizedHudTexture((HudTexEnv *)display, x, y, w, h, alignX, alignY);
}

void RaceRoundMeterBase::drawMeter() {
    if (!this->visible) {
        return;
    }
    endDisplayPass(&hudFontDisplay);
    pglPushMatrix();
    pglLoadIdentity();
    float sx = (float)this->w / (float)(((((HudTexEnv *)this->display)->tex->clamp >> 14) & 0x3ff) + 1);
    float sy = (float)this->h / (float)(((((HudTexEnv *)this->display)->tex->clamp >> 34) & 0x3ff) + 1);
    int ix = alignedDisplayPosition(this->x, this->w, this->alignX);
    float px = (float)(ix + this->w / 2) + this->centerX * sx;
    int iy = alignedDisplayPosition(this->y, this->h, this->alignY);
    float py = (float)(iy + this->h / 2) + this->centerY * sy;
    translateModel(px, py, 0.0f);
    scaleModel(this->needleLen * sx, this->needleRadius * sy, 1.0f);
    this->drawDial();
    this->drawNeedle();
    pglPopMatrix();
}

#if GT3_LARGE_DIAL_BUFFERS
void RaceRoundMeterBase::drawNeedle() {
    pglColor(0xff0000c0);
    pglEnable(6);
    pglAlphaFunc(100, 0.125f);
    float ratio = clamp(value, 0.0f, maxValue + 8.0f) / maxValue;
    float angle = ratio * (endAngle - startAngle) + startAngle;
    float step = lastValue == FLT_MAX ? 0.0f : (angle - lastValue) * 0.125f;
    lastValue = angle;
    float length = needleTip - needleTail;
    for (int i = 0; i < 8; ++i) {
        pglPushMatrix();
        pglRotateZ(angle + step * (i + 1));
        translateModel(needleTail, 0.0f, 0.0f);
        scaleModel(length, length, length);
        submitHudStrip(meterNeedleVertices, 0, 0, 0, 4);
        setGraphOffset(meterNeedleOffsets[i][0], meterNeedleOffsets[i][1]);
        pglPopMatrix();
    }
    pglAlphaFunc(68, 1.0f);
}
#else
void RaceRoundMeterBase::drawNeedle() {
    pglMatrixMode(0);
    pglPushMatrix();
    float ratio = clamp(this->value, 0.0f, this->maxValue + 8.0f) / this->maxValue;
    pglRotateZ(ratio * (this->endAngle - this->startAngle) + this->startAngle);
    translateModel(this->needleTail, 0.0f, 0.0f);
    float length = this->needleTip - this->needleTail;
    scaleModel(length, length, length);
    pglField(1);
    pglColor(0xff000060U);
    pglDisable(6);
    submitHudStrip(meterNeedleVertices, 0, 0, 0, 4);
    pglEnable(6);
    setGraphOffsetY(0.25f);
    pglAlphaFunc(104, 0.5f);
    submitHudStrip(meterNeedleVertices, 0, 0, 0, 4);
    pglAlphaFunc(68, 0.0f);
    pglField(1);
    pglPopMatrix();
}
#endif

void RaceRoundMeterBase::setCenter(float x, float y) {
    this->centerX = x;
    this->centerY = y;
}

void RaceRoundMeterBase::setNeedleSize(float radius, float aspect) {
    needleRadius = radius;
    needleLen = radius * aspect;
}

void RaceRoundMeterBase::setAngleRange(float startDeg, float endDeg) {
    this->startAngle = startDeg + 90.0f;
    this->endAngle = endDeg + 90.0f;
}

RaceRoundMeter::RaceRoundMeter() {
    this->dial = 0;
    this->bufferIndex = -1;
    this->buffers[0] = (void *)(((int)this->bufferMemory[0] + 15) & -16);
    this->buffers[1] = (void *)(((int)this->bufferMemory[1] + 15) & -16);
    this->setCenter(0.5f, 0.5f);
    this->setNeedleSize(150.0f, 1.0f);
    this->maxValue = 1.0f;
    this->setAngleRange(65.0f, 295.0f);
    this->needleTail = -0.1f;
    this->needleTip = 0.95f;
    this->ringRadius = 0.95f;
    this->ringWidth = ROUND_METER_RING_WIDTH;
    this->tickFill = 0.75f;
    this->division = 0.1f;
    this->redline = 0.75f;
    this->tickColor = 0x80d0d0d0U;
    this->redlineColor = 0x800000ffU;
    this->needleColor = 0x80ffffffU;
}

RaceRoundMeter::~RaceRoundMeter() {
}

void RaceRoundMeter::initDial() {
    this->buildDialTex();
}

// Fills a word buffer, using quadword stores for the middle of the run.
void fillWords(int *out, int count, int value) {
    typedef int Quad __attribute__((mode(TI)));
    Quad quad;
    EE_PEXTLW(quad, value, value);
    EE_PCPYLD_DUP_INPLACE(quad);
    int head = (reinterpret_cast<int>(out) >> 2) & 3;
    while (head > 0) {
        *out++ = value;
        --head;
    }
    while (count >= 4) {
        *reinterpret_cast<Quad *>(out) = quad;
        count -= 4;
        out += 4;
    }
    while (count > 0) {
        *out++ = value;
        --count;
    }
}

void RaceRoundMeter::drawDial() {
    if (this->bufferIndex < 0 || this->dial == 0) {
        return;
    }
#if GT3_LARGE_DIAL_BUFFERS
    pglAlphaFunc(104, 0.125f);
    const float (*q)[2] = meterNeedleOffsets;
    for (int i = 7; i >= 0; i--, q++) {
        __pglFlushVertices();
        pgluCallTstrip(this->dial);
        setGraphOffset((*q)[0], (*q)[1]);
    }
    pglAlphaFunc(68, 1.0f);
#else
    pgluCallTstrip(this->dial);
#endif
}

static inline float exactAbs(float value) {
    __asm__ volatile("abs.s %0, %1" : "=f"(value) : "f"(value));
    return value;
}

// The Japanese release smooths the edges of the dial strips with antialiasing;
// the other releases draw them with alpha blending.
#if !GT3_LARGE_DIAL_BUFFERS
enum { kDialPrim = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_AA1 };
#else
enum { kDialPrim = GS_PRIM_TRIANGLE_STRIP | GS_PRIM_ABE };
#endif

// Builds the dial's ring as a display list, one triangle strip for each tick, in the buffer
// that the last one did not use.
void RaceRoundMeter::buildDialTex() {
    float outer = ringRadius + ringWidth;
    float inner = ringRadius;
    float angle = startAngle * 0.017453292f;
    int ticks = (int)(maxValue / division);
    float divisions = (float)ticks;
    float range = exactAbs(endAngle - startAngle);
    int segments = (int)(32.0f / divisions * range / 360.0f);
    // Each strip includes the final pair of vertices at the end of the arc.
    if (segments < 2) segments = 2;
    else if (segments > TStripBuilder::kMaxVertices / 2 - 1)
        segments = TStripBuilder::kMaxVertices / 2 - 1;
    float pitch = (endAngle - startAngle) * 0.017453292f / divisions;
    float ratio = tickFill;
    float increment = pitch * ratio / (float)segments;
    int firstPastRedline = (int)(redline / division);
    float margin = pitch * (1.0f - ratio) * 0.5f;
    if (bufferIndex < 0) bufferIndex = 0;
    else bufferIndex ^= 1;
    TStripBuilder builder(static_cast<TStripChunk *>(buffers[bufferIndex]));
    builder.setPrimFlags(kDialPrim);
    builder.setState(0);
    float point[4];
    point[2] = 0.0f;
    for (int i = 0; i < ticks; ++i) {
        angle += margin;
        unsigned *color = !firstPastRedline || i < firstPastRedline ? &tickColor : &redlineColor;
        builder.endStrip();
        for (int left = segments + 1; left > 0; --left) {
            float sine, cosine;
            sinCosPair(angle, &sine, &cosine);
            float x = cosine * outer;
            float y = sine * outer;
            point[0] = cosine * inner;
            point[1] = sine * inner;
            builder.addVertex(point, 0, 0, color);
            point[0] = x;
            point[1] = y;
            builder.addVertex(point, 0, 0, color);
            angle += increment;
        }
        builder.endStrip();
        angle += margin - increment;
    }
    dial = builder.finish(0, 0);
}

RaceBarMeter::RaceBarMeter() {
}

void RaceBarMeter::draw(void *ctx, int carIndex) {
    endDisplayPass(&hudFontDisplay);
    pglPushMatrix();
    float alpha = clamp(value * 56.0f / maxValue, 4.0f, 64.0f);
    setModelBlendFactors(2, (unsigned char)(int)alpha);
    pglDisable(6);
    pglEnable(4);
    pglColor(0x80ffffff);
    drawSizedHudTexture((HudTexEnv *)display, x, y, w, h,
                        alignX, alignY);
    pglEnable(6);
    pglDisable(4);
    pglPopMatrix();
}

struct MeterTextureRegisters {
    ee_u64 tex0, tex1;
};

struct MeterTextureBinding {
    unsigned char header[24];
    MeterTextureRegisters *registers;
};

struct MeterTextureSlot {
    int textureSet;
    MeterTextureBinding *texture;
};

// Reset MMIN and MTBA when binding the bar texture.
ee_u64 raceBarMeterBindTexEnv(unsigned int meter, unsigned int environment) {
    MeterTextureBinding *texture = reinterpret_cast<MeterTextureBinding *>(environment);
    MeterTextureRegisters *registers = texture->registers;
    reinterpret_cast<MeterTextureSlot *>(meter)->texture = texture;
    ee_u64 tex1 = registers->tex1 & ~0x1e0UL;
    registers->tex1 = tex1;
    return tex1;
}

void RaceBarMeter::setTexture(const char *name) {
    HudTexEnv *texEnv = lookupHudTexture((void *)this->textureSet, name);
    this->bindTexEnv(texEnv);
}

__asm__(".comm __ti21RaceDisplayObjectBase,8,8");
