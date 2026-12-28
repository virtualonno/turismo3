#include "core/graphics/pgl.h"
#include "core/graphics/tire_packet.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/wheel_layout.h"

extern "C" int rand();
extern TirePacket *activeTirePacket;
PglMaterial tireStripMaterial __attribute__((aligned(16))) = {
    { 0.3f, 0.3f, 0.3f, 0.0f },
    { 0.15f, 0.15f, 0.15f, 0.0f },
    { 0.9f, 0.9f, 0.9f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    16.0f,
};

extern "C" void useWheelTexture(TireShape *shape);
extern "C" void drawWheelInstance(TireOwner *owner);
extern "C" void sinCosPair(float angle, float *sine, float *cosine);
// A prebuilt strip of 20 vertices: positions, normals and flat grey colors.
static const unsigned int tireStripPacket[23 * 4] __attribute__((aligned(16))) = {
    0x6c01c0c0, 0x00008014, 0x30164000, 0x00000412,
    0x00000000, 0x6814c000, 0x00000000, 0xbf000000,
    0x3f5db3d7, 0x3f800000, 0xbf000000, 0x3f5db3d7,
    0x00000000, 0x3f000000, 0x3f5db3d7, 0x3f800000,
    0x3f000000, 0x3f5db3d7, 0x00000000, 0x3f800000,
    0x00000000, 0x3f800000, 0x3f800000, 0x00000000,
    0x00000000, 0x3f000000, 0xbf5db3d7, 0x3f800000,
    0x3f000000, 0xbf5db3d7, 0x00000000, 0xbf000000,
    0xbf5db3d7, 0x3f800000, 0xbf000000, 0xbf5db3d7,
    0x00000000, 0xbf800000, 0x00000000, 0x3f800000,
    0xbf800000, 0x00000000, 0x00000000, 0xbf000000,
    0x3f5db3d7, 0x3f800000, 0xbf000000, 0x3f5db3d7,
    0x00000000, 0xbf000000, 0x3f5db3d7, 0x00000000,
    0x3f000000, 0x3f5db3d7, 0x00000000, 0xbf800000,
    0x00000000, 0x00000000, 0x3f800000, 0x00000000,
    0x00000000, 0xbf000000, 0xbf5db3d7, 0x00000000,
    0x3f000000, 0xbf5db3d7, 0x6203c040, 0x000c2402,
    0x6e14c080, 0x80000000, 0x80000000, 0x80000000,
    0x80000000, 0x80000000, 0x80000000, 0x80000000,
    0x80000000, 0x80000000, 0x80000000, 0x80000000,
    0x80000000, 0x80000000, 0x80000000, 0x80000000,
    0x80000000, 0x80000000, 0x80000000, 0x80000000,
    0x80000000, 0x00000000, 0x00000000, 0x00000000,
};
extern const PglDisplayList tireStripList = {
    0, 0, 0, 0, 1, 20, 16, { { const_cast<unsigned int *>(tireStripPacket), 23, 0 } },
};

extern "C" int tirePacketStripCallback(int pass)
{
    return activeTirePacket->prepareStripPass(pass);
}

TirePacket::TirePacket()
{
    lists[0] = 0;
    lists[1] = 0;
    lists[2] = 0;
    hasTread = 0;
    segments = 30;
    bevelShoulder = 1;
    random = rand() * (1.0f / 2147483648.0f);
}

TirePacket::~TirePacket()
{
}

void TirePacket::setupPacket(float stripStart, TireOwner *owner, int segments, int bevelShoulder, int hasInnerWall, int hasTread)
{
    this->owner = owner;
    this->segments = segments;
    this->bevelShoulder = bevelShoulder;
    this->hasTread = hasTread;
    this->hasInnerWall = hasInnerWall;
    this->stripStart = stripStart;
}

void TirePacket::drawPacket()
{
    TireOwner *owner = this->owner;

    bindStripCallback();
    owner->shape->upload();
    useWheelTexture(owner->shape);
    pgluCallTstrip(lists[0]);
    pgluCallTstrip(lists[1]);
    if (owner->hasModel)
        drawWheelInstance(owner);
}

void TirePacket::drawTreadOverlay()
{
    if (lists[2]) {
        pglDisable(4);
        pglDisable(3);
        pglEnable(5);
        pglDepthMask(0);
        pglAlphaFunc(68, 1.0f);
        pgluCallTstrip(lists[2]);
        pglDepthMask(1);
    }
}

int TirePacket::prepareStripPass(int pass)
{
    if (pass == 1)
        return 1;
    if (pass == 2) {
        pglTexParameter(4, 0);
        pglTexParameter(5, 1);
        pglAlphaFunc(88, 1.0f);
        tireStripMaterial.shininess = owner->shape->scale;
        useStripMaterial(&tireStripMaterial);
        return 1;
    }
    return 0;
}

void TirePacket::bindStripCallback()
{
    activeTirePacket = this;
    pgluSetStripMode((int)tirePacketStripCallback);
}

TStripChunk *TirePacket::buildPacket(TStripChunk *buffer)
{
    TirePoint *ring = (TirePoint *)__builtin_alloca((segments + 1) * sizeof(TirePoint));
    buildUnitRing(ring);
    TStripBuilder builder(buffer);
    buildOuterStrips(&builder, ring);
    lists[0] = builder.finish(1, 0);
    buildInnerStrips(&builder, ring);
    lists[1] = builder.finish(0, 0);
    if (hasTread) {
        buildTreadOverlayStrip(&builder, ring);
        lists[2] = builder.finish(0, 0);
    }
    built = 1;
    return builder.cursor;
}

void TirePacket::buildOuterStrips(TStripBuilder *builder, const TirePoint *ring)
{
    builder->setState(2);
    builder->setPrimFlags(60);
    if (owner->shape->flags >> 1 & 1) {
        emitTreadBand(builder, ring, 1, 0, 0);
        emitShoulderBevel(builder, ring, 1, 0, 0, 0);
        emitSidewallBand(builder, ring, 1, 0, 0, 0);
        emitShoulderBevel(builder, ring, 1, 0, 0, 1);
        emitSidewallBand(builder, ring, 1, 0, 0, 1);
    } else {
        emitTreadBand(builder, ring, 1, 0, 0);
        emitShoulderBevel(builder, ring, 1, 0, 0, 0);
        emitSidewallBand(builder, ring, 1, 0, 0, 0);
    }
}

void TirePacket::buildInnerStrips(TStripBuilder *builder, const TirePoint *ring)
{
    builder->setState(0);
    builder->setPrimFlags(44);
    emitDiscCap(builder, ring, 0);
    if (hasInnerWall) {
        if (owner->shape->flags >> 1 & 1) {
            emitDiscCap(builder, ring, 1);
            emitTreadBand(builder, ring, 0, 1, 1);
            emitShoulderBevel(builder, ring, 0, 1, 1, 1);
            emitSidewallBand(builder, ring, 0, 1, 1, 1);
        } else {
            emitDiscCap(builder, ring, 1);
            emitTreadBand(builder, ring, 0, 1, 1);
        }
    }
}

void TirePacket::buildTreadOverlayStrip(TStripBuilder *builder, const TirePoint *ring)
{
    builder->setState(0);
    builder->setPrimFlags(108);
    if (hasTread)
        emitTreadFadeBand(builder, ring);
}

float TirePacket::bevelRatio()
{
    if (owner->shape->flags >> 1 & 1)
        return 0.3f;
    return 0.25f;
}

// The tread spans the axle. Only the two-sided profile turns both edges
// down towards the sidewalls.
void TirePacket::emitTreadBand(TStripBuilder *builder, const TirePoint *ring,
                            int textured, int colored, int flip)
{
    TireOwner *owner = this->owner;
    int wheel = owner->wheel;
    int odd = wheel & 1;
    int mirrored = owner->layout->mirrored(wheel);
    float profile = bevelRatio();
    float bevel = (owner->treadRadius - owner->outerRadius) * profile;

    float u, step;
    int reverseU = odd != 0;
    if (mirrored ? (reverseU ^ 1) != 0 : reverseU != 0) {
        u = 0.0f + random;
        step = (float)owner->shape->span / segments;
    } else {
        u = (float)owner->shape->span + random;
        step = -(float)owner->shape->span / segments;
    }

    float v;
    if (bevelShoulder) v = 0.5f;
    else v = 1.0f - 0.375f / (1.0f - bevelRatio());
    float left = (bevelShoulder ? bevel : 0.0f) + stripStart;
    float right;
    if (owner->shape->flags >> 1 & 1) {
        if (bevelShoulder) right = owner->width - bevel;
        else right = owner->width;
    } else {
        right = owner->width;
    }
    float radius = owner->treadRadius;
    float inv = 1.0f / owner->outerRadius;
    radius *= inv;
    right *= inv;
    left *= inv;
    if (flip) {
        float tmp = right;
        right = left;
        left = tmp;
    }
    float nx = -0.70710677f;
    if (bevelShoulder) nx = -0.38268343f;
    float nr = 0.70710677f;
    if (bevelShoulder) nr = 0.9238795f;

    float position[3], normal[3], texcoord[2];
    unsigned int color;
    builder->endStrip();
    for (int i = 0; i < segments + 1; ++i) {
        color = 0x80000000;
        float *n = colored ? 0 : normal;
        float *t = textured ? texcoord : 0;
        unsigned *c = colored ? &color : 0;
        float y = ring[i].x, z = ring[i].y;
        float py = radius * y, pz = radius * z;
        float ny = nr * y, nz = nr * z;

        position[0] = left;
        position[1] = py;
        position[2] = pz;
        normal[0] = nx;
        normal[1] = ny;
        normal[2] = nz;
        texcoord[0] = u;
        texcoord[1] = v;
        builder->addVertex(position, n, t, c);

        position[0] = right;
        position[1] = py;
        position[2] = pz;
        if (owner->shape->flags >> 1 & 1) {
            normal[0] = -nx;
            normal[1] = ny;
            normal[2] = nz;
        } else {
            normal[0] = 0.0f;
            normal[1] = y;
            normal[2] = z;
        }
        texcoord[0] = u;
        texcoord[1] = 0.0f;
        builder->addVertex(position, n, t, c);
        u += step;
    }
    builder->endStrip();
}

// Run from the rim to the shoulder. The opposite side reverses the winding
// of the ring, independently of the direction of the texture.
void TirePacket::emitSidewallBand(TStripBuilder *builder, const TirePoint *ring,
                            int textured, int colored, int flip, int side)
{
    TireOwner *owner = this->owner;
    int mirrored = owner->layout->mirrored(owner->wheel);
    float profile = bevelRatio();
    float bevel = (owner->treadRadius - owner->outerRadius) * profile;

    float u, step;
    if (mirrored) {
        u = 0.0f + random;
        step = (float)owner->shape->span / segments;
    } else {
        u = (float)owner->shape->span + random;
        step = -(float)owner->shape->span / segments;
    }

    float innerV = 1.0f, v;
    if (bevelShoulder) v = 0.625f;
    else v = innerV - 0.375f / (1.0f - bevelRatio());
    float x = side ? owner->width : stripStart;
    float inner = owner->outerRadius;
    float outer = owner->treadRadius - (bevelShoulder ? bevel : 0.0f);
    float inv = 1.0f / owner->outerRadius;
    inner *= inv;
    x *= inv;
    outer *= inv;
    float innerNX = -0.70710677f;
    float innerNR = -0.70710677f;
    float outerNX = -0.70710677f;
    if (bevelShoulder) outerNX = -0.9238795f;
    float outerNR = 0.70710677f;
    if (bevelShoulder) outerNR = 0.38268343f;
    if (side) {
        outerNX = -outerNX;
        innerNX = 0.70710677f;
    }

    float position[3], normal[3], texcoord[2];
    unsigned int color;
    builder->endStrip();
    for (int i = 0; i < segments + 1; ++i) {
        color = 0x80000000;
        float *n = colored ? 0 : normal;
        float *t = textured ? texcoord : 0;
        unsigned *c = colored ? &color : 0;

        int reverse = flip != 0;
        float y, z;
        if (side ? (reverse ^ 1) != 0 : reverse != 0) {
            y = ring[segments - i].x;
            z = ring[segments - i].y;
        } else {
            y = ring[i].x;
            z = ring[i].y;
        }
        float iy = inner * y, iz = inner * z;
        float iny = innerNR * y, inz = innerNR * z;
        float py = outer * y, pz = outer * z;
        float ny = outerNR * y, nz = outerNR * z;

        position[0] = x;
        normal[0] = innerNX;
        position[1] = iy;
        position[2] = iz;
        normal[1] = iny;
        normal[2] = inz;
        texcoord[0] = u;
        texcoord[1] = innerV;
        builder->addVertex(position, n, t, c);

        position[0] = x;
        position[1] = py;
        position[2] = pz;
        normal[0] = outerNX;
        normal[1] = ny;
        normal[2] = nz;
        texcoord[0] = u;
        texcoord[1] = v;
        builder->addVertex(position, n, t, c);
        u += step;
    }
    builder->endStrip();
}

// Bridge the shoulder with a bevel. Its two normals meet the sidewall
// and tread at 22.5 and 67.5 degrees to the axle.
void TirePacket::emitShoulderBevel(TStripBuilder *builder, const TirePoint *ring,
                            int textured, int colored, int flip, int side)
{
    TireOwner *owner = this->owner;
    if (!bevelShoulder) return;
    int wheel = owner->wheel;
    int odd = wheel & 1;
    int mirrored = owner->layout->mirrored(wheel);
    float profile = bevelRatio();
    float bevel = (owner->treadRadius - owner->outerRadius) * profile;
    float outer = owner->treadRadius;

    float u, step;
    int reverseU = odd != 0;
    if (mirrored ? (reverseU ^ 1) != 0 : reverseU != 0) {
        u = 0.0f + random;
        step = (float)owner->shape->span / segments;
    } else {
        u = (float)owner->shape->span + random;
        step = -(float)owner->shape->span / segments;
    }

    float innerV = 0.625f, v = 0.5f;
    float inner = owner->treadRadius;
    float outerX = side ? owner->width - bevel : bevel + stripStart;
    float outerNX = -0.38268343f, outerNR = 0.9238795f;
    float innerX = side ? owner->width : stripStart;

    inner -= bevel;
    float innerNX = -0.9238795f, innerNR = 0.38268343f;
    float inv = 1.0f / owner->outerRadius;
    outer *= inv;
    outerX *= inv;
    innerX *= inv;
    inner *= inv;
    if (side) {
        outerNX = -outerNX;
        innerNX = 0.9238795f;
    }

    float position[3], normal[3], texcoord[2];
    unsigned int color;
    builder->endStrip();
    for (int i = 0; i < segments + 1; ++i) {
        color = 0x80000000;
        float *n = colored ? 0 : normal;
        float *t = textured ? texcoord : 0;
        unsigned *c = colored ? &color : 0;

        int reverse = flip != 0;
        float y, z;
        if (side ? (reverse ^ 1) != 0 : reverse != 0) {
            y = ring[segments - i].x;
            z = ring[segments - i].y;
        } else {
            y = ring[i].x;
            z = ring[i].y;
        }
        float iy = inner * y, iz = inner * z;
        float iny = innerNR * y, inz = innerNR * z;
        float py = outer * y, pz = outer * z;
        float ny = outerNR * y, nz = outerNR * z;

        position[0] = innerX;
        normal[0] = innerNX;
        position[1] = iy;
        position[2] = iz;
        normal[1] = iny;
        normal[2] = inz;
        texcoord[0] = u;
        texcoord[1] = innerV;
        builder->addVertex(position, n, t, c);

        position[0] = outerX;
        position[1] = py;
        position[2] = pz;
        normal[0] = outerNX;
        normal[1] = ny;
        normal[2] = nz;
        texcoord[0] = u;
        texcoord[1] = v;
        builder->addVertex(position, n, t, c);
        u += step;
    }
    builder->endStrip();
}

void TirePacket::emitDiscCap(TStripBuilder *builder, const TirePoint *ring, int side)
{
    float width, height, scale, inv;
    int down, up, i, index;
    float position[3];
    unsigned int color;

    width = owner->width;
    if (owner->shape->flags >> 1 & 1) {
        height = owner->outerRadius;
        scale = height;
    } else {
        height = owner->treadRadius;
        scale = owner->outerRadius;
    }
    inv = 1.0f / scale;
    down = segments;
    up = 1;
    width *= inv;
    height *= inv;
    builder->endStrip();
    for (i = 0; i < segments; i++) {
        color = 0x80000000;
        int odd = i & 1;
        if (side ? (odd ^ 1) != 0 : odd != 0)
            index = down--;
        else
            index = up++;
        position[0] = width;
        position[1] = height * ring[index].x;
        position[2] = height * ring[index].y;
        builder->addVertex(position, 0, 0, &color);
    }
    builder->endStrip();
}

// Fade the tread strip across the tire and towards the ends of the half-ring.
void TirePacket::emitTreadFadeBand(TStripBuilder *builder, const TirePoint *ring)
{
    float lift = 0.003f;
    float left = -owner->width * 0.5f + 0.02f;
    float right = owner->width * 0.5f + 0.02f;
    int center = segments / 4 + 1;
    float falloff = 256.0f / (center * center);
    float radius = owner->treadRadius;
    float scale = (owner->treadWidth * 0.5f) / radius;
    float position[3];
    unsigned int clear, color;

    builder->endStrip();
    for (int i = 0; i < segments / 2 + 1; ++i) {
        float y = radius * ring[i].x + lift;
        float z = radius * ring[i].y * scale;
        int alpha = 0;
        if (i != 0 && i != segments / 2) {
            int distance = i - center;
            alpha = 256 - (int)((distance * distance) * falloff);
            if (alpha > 255) alpha = 255;
            if (alpha < 0) alpha = 0;
        }
        clear = 0;
        color = (unsigned int)alpha << 24;
        position[0] = left;
        position[1] = y;
        position[2] = z;
        builder->addVertex(position, 0, 0, &clear);
        position[0] = right;
        position[1] = y;
        position[2] = z;
        builder->addVertex(position, 0, 0, &color);
    }
    builder->endStrip();
}

void TirePacket::buildUnitRing(TirePoint *ring)
{
    float sine, cosine, x, y, t;
    int i;

    sinCosPair(6.2831855f / segments, &sine, &cosine);
    x = 0.0f;
    y = 1.0f;
    for (i = 0; i < segments; i++) {
        ring[i].x = x;
        ring[i].y = y;
        t = sine * y + cosine * x;
        y = cosine * y - sine * x;
        x = t;
    }
    ring[segments].x = 0.0f;
    ring[segments].y = 1.0f;
}

void drawFallbackTireStrip()
{
    pglDisable(15);
    pgluCallTstrip(const_cast<PglDisplayList *>(&tireStripList));
    pglEnable(15);
}

int TirePacket::isPacketBuilt() const
{
    return built;
}

TirePacket *activeTirePacket __attribute__((section(".sdata"), aligned(4))) = 0;
