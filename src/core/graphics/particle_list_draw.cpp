#include "core/graphics/ee_math.h"
#include "core/graphics/packed_point.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_project.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_vu.h"
#include "core/graphics/surface.h"
#include "core/graphics/vram.h"
#include "core/race/particle_pool.h"
#include "core/race/sprite_sorter.h"
#include "core/system/pdistd_heap.h"
#include "core/system/vu0_random.h"
#include "ee_hw.h"
#include "ps2_hw.h"

extern const int particleKindForType[] = {
    0, 0, 1, 2, 3, 4, 5, 0, 0, 0, 0, 0,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5
};
extern const float particleSubtypeScale[8] = {
    0.995322f, 0.00440771f, 0.118569f, 0.510142f,
    0.0352504f, 0.767226f, 0.276326f, 0.941884f
};
extern const float particleTurnScale[8] = {
    0.00661152f, 1.0f, 0.726524f, 0.404117f,
    0.99552f, 0.177035f, 0.699705f, 0.0528541f
};

// The operand is the computed address itself, so the hint reaches the stack slot holding it.
#define PREFETCH(address) EE_PREF_LOAD(address)

ParticlePool::ParticlePool() {
    buffer = (ParticleEntry *)pdistd::memalign(64, 256 * sizeof(ParticleEntry));
    count = 0;
    reset();
}

ParticlePool::~ParticlePool() {
    pdistd::free(buffer);
}

void ParticlePool::reset() {
    int i;

    activeHead = -1;
    freeHead = 0;
    for (i = 0; i < 255; i++)
        buffer[i].next = i + 1;
    buffer[255].next = -1;
    for (i = 0; i < 11; i++)
        buckets[i] = 0;
    vu0RandomSeed(0.1f);
}

void ParticlePool::setCount(int n) {
    count = n;
}

void ParticlePool::emit(const ParticleEmitter *emitter) {
    int kind = particleKindForType[emitter->type];
    if (settings->kinds[kind].threshold < 0.01f)
        return;
    if (++buckets[kind] > settings->kinds[kind].interval)
        buckets[kind] = 0;

    float intensity = emitter->intensity;
    if (intensity <= 0.001f)
        return;

    int idx = freeHead;
    if (idx < 0) {
        idx = findOldest();
    } else {
        freeHead = buffer[idx].next;
        buffer[idx].next = activeHead;
        activeHead = idx;
    }
    ParticleEntry *e = &buffer[idx];

    int sub = (int)(vu0Random() * 8.0f);
    if (sub > 7)
        sub = 7;
    intensity *= particleSubtypeScale[sub];
    e->type = sub;
    if (emitter->flags & 1)
        e->type = sub | 0x20;
    e->group = kind;

    float tint = settings->tint;
    float shade = emitter->shade * (1.0f - tint) + tint;
    e->color = pglPackColor(settings->kinds[kind].color[0] * shade,
                            settings->kinds[kind].color[1] * shade,
                            settings->kinds[kind].color[2] * shade, 0.0f, 128.0f);
    e->size = settings->kinds[kind].size * intensity;
    e->scale = intensity;
    e->spin = settings->kinds[kind].spin * ((vu0Random() - 0.2f) * 0.3f + 1.0f);
    e->angle = vu0Random() * 360.0f;
    e->age = intensity + (1.0f - intensity) * settings->kinds[kind].fade;

    float life = vu0Random() * ((float)settings->kinds[kind].interval + 0.2f) + 1.0f;
    if (life >= 255.0f)
        life = 255.0f;
    e->life = (int)(life * 256.0f);
    e->frame = (int)(vu0Random() * 64.0f);
    e->alpha = (int)(((vu0Random() - 0.5f) * 0.2f + 1.0f) * 128.0f);

    e->position[0] = emitter->position[0];
    e->position[1] = emitter->position[1];
    e->position[2] = emitter->position[2];
    e->ground[0] = emitter->ground[0];
    e->ground[1] = emitter->ground[1];
    e->ground[2] = emitter->ground[2];
    e->ground[3] = emitter->ground[3];
    e->groundHeight = -(e->ground[0] * e->position[0] + e->ground[2] * e->position[2] + e->ground[3]) / e->ground[1];
}

int ParticlePool::findOldest() {
    int best = 0;
    float bestVal = 1e7f;
    for (int idx = activeHead; idx >= 0; ) {
        ParticleEntry *e = &buffer[idx];
        float life = e->age;
        float v = e->scale * life;
        int next = e->next;
        if (bestVal > v) {
            best = idx;
            bestVal = v;
        }
        idx = next;
    }
    return best;
}

/* A particle ends once it has faded out or sunk below the ground by more than its size. */
static inline bool isSpent(const ParticleEntry *e, float margin) {
    bool spent = e->scale <= 0.0f;
    if (!spent && e->position[1] + e->size * 1.2071068f + margin < e->groundHeight) spent = true;
    return spent;
}

/* Moves every live particle on by one step and returns the spent ones to the free list. */
void advanceRaceParticles(void *particles, float time) {
    ParticlePool *pool = (ParticlePool *)particles;
    int previous = -1;
    int index = pool->activeHead;
    while (index >= 0) {
        ParticleEntry *e = &pool->buffer[index];
        int next = e->next;
        if (next >= 0) PREFETCH(&pool->buffer[next]);

        float turn = pool->settings->kinds[e->group].turn;
        if (!(e->type & 0x20)) turn = -turn;
        float size = e->size;
        if (size < 1.0f) size = 1.0f;
        turn *= particleTurnScale[e->type & 7] / size;
        e->angle += turn * time;
        e->size += pool->settings->kinds[e->group].grow * time * (e->alpha * (1.0f / 128.0f));
        e->scale -= pool->settings->kinds[e->group].shrink * time * (e->life * (1.0f / 256.0f));
        e->spin -= time * 9.81f * pool->settings->kinds[e->group].gravity;
        e->position[1] += e->spin * time;
        if (e->angle > 360.0f) e->angle -= 360.0f;
        if (e->angle < 0.0f) e->angle += 360.0f;

        if (isSpent(e, 0.0f)) {
            if (previous >= 0) pool->buffer[previous].next = e->next;
            else pool->activeHead = e->next;
            e->next = pool->freeHead;
            pool->freeHead = index;
        } else {
            previous = index;
        }
        index = next;
    }
}

extern "C" void setHudDrawMode(int mask);
extern "C" void pglTexRecti(int x0, int y0, int x1, int y1, int srcU0, int srcV0, int srcU1, int srcV1);
extern "C" void drawParticleList(SpriteSorter *, int);

extern "C" void drawParticleLayer(SpriteSorter *pool, Surface *source, int mode) {
    int dx = pool->scene->widthDivisor;
    int dy = pool->scene->heightDivisor;
    if (dx > 64) dx = 1;
    if (dy > 64) dy = 1;
    if (dx <= 0) dx = 1;
    if (dy <= 0) dy = 1;
    if (dx == 1 && dy == 1) {
        drawParticleList(pool, mode);
        return;
    }
    int width = ((source->width + 63) & ~63) / dx;
    int height = source->height / dy;
    Surface color(0, width, height);
    Surface depth(49, width, height);
    depth.copyFrom(source, 0, 0);
    pglPushAttrib(2183);
    color.bindDraw();
    depth.bindDepth();
    pglClearColor(0);
    setHudDrawMode(1);
    drawParticleList(pool, 1);
    pglPopAttrib();
    color.bindTexture();
    pglDisable(5);
    pglDisable(8);
    pglEnable(6);
    pglAlphaFunc(104, 1.0f);
    pglDepthMask(0);
    pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    int fullWidth = source->width;
    int fullHeight = source->getDisplayHeight();
    pglTexRecti(0, 0, fullWidth, fullHeight, 0, 0, depth.width - (dy > 1), depth.height - (dx > 1));
    pglDepthMask(1);
}

extern VramPool gVramPool;

void sinCosDeg(float *sine, float *cosine, float angle);
void useStripTexture(PglTexture *texture);
extern "C" {
void pglGetTransformOffset(float *offset);
void pglTransposeMatrix();
unsigned int pglPrimitiveFlags(int primitive);
void reorderParticleStrip(SpriteSorter *, int count, float *pos, float *uv);
}
void drawParticleSprite(SpriteSorter *sorter, const SpriteDepth *entry);
void drawParticleQuad(SpriteSorter *sorter, float *points, unsigned color, int frame);
void submitParticleStrip(SpriteSorter *sorter, float *points, const float *uvs, unsigned firstColor, unsigned color, int count);

void drawGroundedParticle(SpriteSorter *sorter, const SpriteDepth *entry);

#define PREFETCH_NEXT(address) EE_PREF_LOAD_OFFSET(address, 64)

#define LOAD_PACKED_POINT(point) do { \
        long xy_ = ((const ModelSet::PackedPoint *)(point))->xy; \
        long z_ = ((const ModelSet::PackedPoint *)(point))->z; \
        EE_PCPYLD_INPLACE(z_, xy_); \
        VU0_QMTC2_NI(z_, 16); \
    } while (0)
#define STORE_PACKED_POINT(out) do { \
        long xy_; \
        int z_; \
        VU0_QMFC2_NI(xy_, 16); \
        EE_PCPYUD(z_, xy_, xy_); \
        ((ModelSet::PackedPoint *)(out))->xy = xy_; \
        ((ModelSet::PackedPoint *)(out))->z = z_; \
    } while (0)

#define LOAD_UNALIGNED(v, vector) do { \
        long xy_ = ((const UnalignedVector *)(vector))->xy; \
        long zw_ = ((const UnalignedVector *)(vector))->zw; \
        EE_PCPYLD_INPLACE(zw_, xy_); \
        VU0_QMTC2_NI(zw_, v); \
    } while (0)

/* The tag of a strip whose registers follow as a list: color, texture coordinate
   and undrawn vertex, the same again, the other color, then drawn vertices. */
#define PUT_STRIP_TAG(out, count) do { \
        ((unsigned long *)(out))[0] = (long)((count) * 2 + 2) << 60 | 0x0400000000008001L; \
        ((unsigned long *)(out))[1] = 0x42424242421c2c21L; \
    } while (0)
#define SET_COLOR(out, color) do { \
        (out)[0] = (color); \
        (out)[1] = 0x3f800000; \
    } while (0)
#define BEGIN_STRIP(packet, start, count, color) do { \
        unsigned *out_ = (start); \
        PUT_STRIP_TAG(out_, count); \
        SET_COLOR(out_ + 4, color); \
        out_ += 6; \
        (packet) = out_; \
    } while (0)
#define PUT_COLOR(packet, color) do { \
        unsigned *out_ = (packet); \
        out_[0] = (color); \
        out_[1] = 0x3f800000; \
        out_ += 2; \
        (packet) = out_; \
    } while (0)

/* The unaligned store is one statement, so an aligned destination keeps it. */
#define STORE_DOUBLEWORD(out, value) EE_SDL_SDR_MEM(*(UnalignedPoint *)(out), value)
#define STORE_VECTOR(out) do { \
        long xy_, zw_; \
        VU0_QMFC2_NI(xy_, 16); \
        EE_PCPYUD(zw_, xy_, xy_); \
        STORE_DOUBLEWORD(out, xy_); \
        STORE_DOUBLEWORD((out) + 2, zw_); \
    } while (0)

/* Collects the particles in view, sorts them unless their alpha function is 72,
   and draws them; only mode 0 splits the small ones at the ground. */
extern "C" void drawParticleList(SpriteSorter *sorter, int mode) {
    if (!sorter->textures) return;
    pglGetTransformOffset(&sorter->nearOpacity);
    float projection[16];
    pglMatrixMode(1);
    pglStoreMatrix(projection);
    pglMatrixMode(0);
    float nearPlane = projection[14] / (projection[10] - 1.0f);
    float farPlane = projection[14] / (projection[10] + 1.0f);
    SpriteDepth entries[256];
    SpriteDepth *out = entries;
    int index = sorter->first;
    while (index >= 0) {
        if (sorter->sprites[index].next >= 0) PREFETCH(&sorter->sprites[sorter->sprites[index].next]);
        const ParticleSprite *sprite = &sorter->sprites[index];
        VU_WAIT();
        LOAD_PACKED_POINT(sprite->position);
        VU_TRANSFORM(16, 28, 29, 30, 31, 16, 0);
        STORE_PACKED_POINT(out);
        float z = out->depth;
        if (nearPlane < -z && -z < farPlane) {
            float scale = -1.0f / z;
            float size = sprite->size * 1.2071068f * scale;
            float x = out->x * projection[0] + z * projection[8];
            float y = out->y * projection[5] + z * projection[9];
            x *= scale;
            y *= scale;
            float width = projection[0] * size;
            float height = projection[5] * size;
            if (width < 2.4142137f && x - width < 1.0f && x + width > -1.0f && y - height < 1.0f && y + height > -1.0f) {
                out->sprite = index;
                ++out;
            }
        }
        index = sorter->sprites[index].next;
    }
    bool blended = sorter->scene->alphaTest != 72;
    int count = out - entries;
    if (blended) sorter->sortByDepth(entries, 0, count - 1);
    pglDisable(4);
    pglEnable(6);
    pglEnable(5);
    pglEnable(2);
    pglDepthMask(0);
    pglDisable(8);
    if (sorter->scene->alphaTest == 72) pglAlphaFunc(72, 1.0f);
    else pglAlphaFunc(68, 1.0f);
    gVramPool.uploadTexTable(sorter->textures);
    useStripTexture(sorter->textures->entries);
    pglTexParameter(0, 1);
    pglTexParameter(1, 0);
    pglTexParameter(4, 1);
    pglTexParameter(5, 1);
    __pglFlushVertices();
    pglPushMatrix();
    /* A plane transforms by the inverse transpose. */
    unsigned char viewStorage[16 * sizeof(float) + 15];
    sorter->view = (float *)(((unsigned)viewStorage + 15) & ~15);
    pglInvertRigidMatrix();
    pglTransposeMatrix();
    pglStoreMatrix(sorter->view);
    pglLoadIdentity();
    __pglFlushVertices();
    sorter->packetStart = (unsigned *)pglAppendGIFPacket(0);
    sorter->packet = sorter->packetStart;
    PUT_REGISTER(*(PglRegisterWrite **)&sorter->packet, GIF_PACKED_AD(1), GS_REG_AD);
    PUT_REGISTER(*(PglRegisterWrite **)&sorter->packet, pglPrimitiveFlags(4), 0);
    if (count) PREFETCH(&sorter->sprites[entries[0].sprite]);
    int i;
    switch (mode) {
    case 0:
        for (i = 0; i < count; ++i) {
            if (i + 1 < count) PREFETCH(&sorter->sprites[entries[i + 1].sprite]);
            if (sorter->sprites[entries[i].sprite].size > 3.0f) drawParticleSprite(sorter, &entries[i]);
            else drawGroundedParticle(sorter, &entries[i]);
        }
        break;
    case 1:
        for (i = 0; i < count; ++i) {
            if (i + 1 < count) PREFETCH(&sorter->sprites[entries[i + 1].sprite]);
            drawParticleSprite(sorter, &entries[i]);
        }
        break;
    }
    pglAppendGIFPacket(((unsigned)sorter->packet - (unsigned)sorter->packetStart) >> 4);
    pglPopMatrix();
    pglDisable(6);
    pglDepthMask(1);
}

/* Appends one triangle strip in the space of the clip matrix. The first two
   vertices take one color, which the vertices from the third on replace. */
void submitParticleStrip(SpriteSorter *sorter, float *points, const float *uvs, unsigned firstColor, unsigned color, int count) {
    unsigned *packet;
    pgluLoadClipMatrix();
    BEGIN_STRIP(packet, sorter->packet, count, firstColor);
    for (int i = 0; i < count; ++i) {
        PREFETCH_NEXT(packet);
        LOAD_UNALIGNED(1, points);
        VU_TRANSFORM(1, 24, 25, 26, 27, 1, 0);
        VU0_VDIV_W(1);
        if (i == 2) PUT_COLOR(packet, color);
        VU0_VMINI_XYZW(1, 1, 21);
        /* Adds a texture coordinate and the point in vf1, whose division by w is still
           running, as XYZF: 16-bit x and y, 24-bit z and 8-bit fog. */
        while (1) {
            unsigned *out_ = packet;
            out_[0] = ((const unsigned *)uvs)[0];
            out_[1] = ((const unsigned *)uvs)[1];
            vu0_vwaitq();
            VU0_VMULQ_XYZW(1, 1);
            VU0_TO_VIEWPORT_VF(1);
            VU0_VFTOI4_XYZW(1, 1);
            u_long128 fixed_;
            long xy_;
            unsigned long z_, fog_;
            VU0_QMFC2_NI(fixed_, 1);
            EE_PCPYUD_SELF(z_, fixed_);
            EE_PPACH_ZERO_INPLACE(fixed_);
            __asm__ volatile("move %0, %1" : "=r"(xy_) : "r"(fixed_));
            fog_ = z_ >> 36;
            z_ >>= 4;
            z_ &= 0xffffff;
            *(unsigned long *)(out_ + 2) = fog_ << 56 | z_ << 32 | (xy_ & 0xffffffff);
            out_ += 4;
            packet = out_;
            break;
        }
        points += 3;
        uvs += 2;
    }
    sorter->packet = packet;
}

extern const float spriteUV[4][8] __attribute__((aligned(16))) = {
    { 0.00390625f, 0.0078125f, 0.24609375f, 0.0078125f, 0.00390625f, 0.9921875f, 0.24609375f, 0.9921875f },
    { 0.25390625f, 0.0078125f, 0.49609375f, 0.0078125f, 0.25390625f, 0.9921875f, 0.49609375f, 0.9921875f },
    { 0.50390625f, 0.0078125f, 0.74609375f, 0.0078125f, 0.50390625f, 0.9921875f, 0.74609375f, 0.9921875f },
    { 0.75390625f, 0.0078125f, 0.99609375f, 0.0078125f, 0.75390625f, 0.9921875f, 0.99609375f, 0.9921875f },
};

void drawParticleSprite(SpriteSorter *sorter, const SpriteDepth *entry) {
    int index = entry->sprite;
    ParticleSprite *sprite = &sorter->sprites[index];
    unsigned color = sorter->spriteColor(entry);
    float points[12], sine, cosine;
    sinCosDeg(&sine, &cosine, sprite->rotation);
    float b = (cosine - sine) * sprite->size;
    float a = (sine + cosine) * sprite->size;
    float x = entry->x, y = entry->y, z = entry->depth;
    points[0] = x + b;
    points[1] = y + a;
    points[3] = x - a;
    points[4] = y + b;
    points[6] = x + a;
    points[7] = y - b;
    points[9] = x - b;
    points[10] = y - a;
    points[2] = z;
    points[5] = z;
    points[8] = z;
    points[11] = z;
    submitParticleStrip(sorter, points, spriteUV[index & 3], color, color, 4);
}

void drawParticleQuad(SpriteSorter *sorter, float *points, unsigned color, int frame) {
    float x = points[6], y = points[7], z = points[8];
    points[6] = points[9];
    points[7] = points[10];
    points[8] = points[11];
    points[9] = x;
    points[10] = y;
    points[11] = z;
    submitParticleStrip(sorter, points, spriteUV[frame], color, color, 4);
}

/* The corners of each texture frame in the order of the quad's outline. */
extern const float spriteOutlineUV[4][4][2] = {
    { { 0.00390625f, 0.0078125f }, { 0.24609375f, 0.0078125f }, { 0.24609375f, 0.9921875f }, { 0.00390625f, 0.9921875f } },
    { { 0.25390625f, 0.0078125f }, { 0.49609375f, 0.0078125f }, { 0.49609375f, 0.9921875f }, { 0.25390625f, 0.9921875f } },
    { { 0.50390625f, 0.0078125f }, { 0.74609375f, 0.0078125f }, { 0.74609375f, 0.9921875f }, { 0.50390625f, 0.9921875f } },
    { { 0.75390625f, 0.0078125f }, { 0.99609375f, 0.0078125f }, { 0.99609375f, 0.9921875f }, { 0.75390625f, 0.9921875f } },
};

static inline const ParticlePool *poolOf(const SpriteSorter *sorter) {
    return (const ParticlePool *)sorter;
}

/* Draws a sprite that may cross the ground, split into the part above it and the
   part below, which is flattened onto it. */
void drawGroundedParticle(SpriteSorter *sorter, const SpriteDepth *entry) {
    int index = entry->sprite;
    ParticleSprite *sprite = &sorter->sprites[index];
    unsigned color = sorter->spriteColor(entry);
    float points[4][3], plane[4], projected[4][3];
    float entryPoint[5], exitPoint[5];
    float positions[5][3], uvs[5][2];
    float sine, cosine;
    float radius = sprite->size * 2.0f;
    sinCosDeg(&sine, &cosine, sprite->rotation);
    sine *= sprite->size;
    cosine *= sprite->size;
    float b = cosine - sine, a = cosine + sine;
    float x = entry->x, y = entry->y, z = entry->depth;
    points[0][0] = x + b;
    points[0][1] = y + a;
    points[0][2] = z;
    points[1][0] = x - a;
    points[1][1] = y + b;
    points[1][2] = z;
    points[2][0] = x - b;
    points[2][1] = y - a;
    points[2][2] = z;
    points[3][0] = x + a;
    points[3][1] = y - b;
    points[3][2] = z;

    VU_WAIT();
    VU_LOAD(20, sorter->view);
    VU_LOAD(21, sorter->view + 4);
    VU_LOAD(22, sorter->view + 8);
    VU_LOAD(23, sorter->view + 12);
    LOAD_UNALIGNED(16, sprite->ground);
    VU_TRANSFORM(16, 20, 21, 22, 23, 16, 16);
    STORE_VECTOR(plane);

    int frame = index & 3;
    sorter->uvs = spriteOutlineUV[frame];
    sorter->plane = plane;
    sorter->vertices = points;
    if (plane[3] < 0.0f) {
        drawParticleQuad(sorter, points[0], color, frame);
        return;
    }
    int below = 0;
    int bit;
    int i;
    for (i = 0, bit = 1; i < 12; i += 3, bit <<= 1) {
        if ((*points)[i] * plane[0] + (*points)[i + 1] * plane[1] + (*points)[i + 2] * plane[2] + plane[3] < 0.0f) {
            below |= bit;
            poolOf(sorter)->projectToPlane(projected[0] + i, *points + i);
        }
    }
    if (below == 0 || below == 15) {
        drawParticleQuad(sorter, points[0], color, frame);
        return;
    }

    /* Each step looks at a corner and the next one. The outline comes out of the
       ground after corner "leave" and goes into it after corner "enter". */
    int enter = -1, leave = -1;
    below <<= 4;
    int pair;
    for (i = 0, pair = 0x33, bit = 0x10; i < 4; ++i, pair <<= 1, bit <<= 1) {
        int hit = below & pair;
        if (hit != 0 && hit != (pair & 0xf0)) {
            if (hit == bit) {
                leave = i;
                float t = poolOf(sorter)->clipEdge(exitPoint, i);
                poolOf(sorter)->clampToRadius(exitPoint, projected[i], radius * t);
            } else {
                enter = i;
                float t = poolOf(sorter)->clipEdge(entryPoint, i);
                /* The original does not wrap the last corner's successor. */
                poolOf(sorter)->clampToRadius(entryPoint, projected[i + 1], radius * (1.0f - t));
            }
        }
    }
    int count = poolOf(sorter)->appendClipped(enter, leave, positions[0], uvs[0], entryPoint, exitPoint, projected);
    reorderParticleStrip(sorter, count, positions[0], uvs[0]);
    submitParticleStrip(sorter, positions[0], uvs[0], color, sprite->color, count);
    count = poolOf(sorter)->appendClipped(leave, enter, positions[0], uvs[0], exitPoint, entryPoint, points);
    reorderParticleStrip(sorter, count, positions[0], uvs[0]);
    submitParticleStrip(sorter, positions[0], uvs[0], color, color, count);
}

static inline float lesser(float a, float b) {
    return ee_min_s(a, b);
}

// Packs the sprite's opacity into the top byte of its color.
unsigned SpriteSorter::spriteColor(const SpriteDepth *entry) {
    float distance = fadeDistance / -entry->depth;
    const ParticleSprite *sprite = &sprites[entry->sprite];
    float opacity = sprite->fade * sprite->strength * scene->kinds[sprite->kind].threshold;
    if (scene->flags & 0x40000) {
        distance = lesser(distance, 1.0f) * opacityRange;
        distance += nearOpacity;
        opacity *= distance;
    } else {
        opacity *= 255.0f;
    }
    int alpha = (int)opacity;
    if (alpha > 128)
        alpha = 128;
    return sprite->color | alpha << 24;
}

void ParticlePool::projectToPlane(float *out, const float *in) const {
    float dot = in[0] * plane[0] + in[1] * plane[1] + in[2] * plane[2];
    float t = -plane[3] / dot;
    out[0] = t * in[0];
    out[1] = t * in[1];
    out[2] = t * in[2];
}

float ParticlePool::clipEdge(float *out, int i) const {
    int j = (i + 1) & 3;
    const float *a = vertices[i];
    const float *b = vertices[j];
    const float *ua = uvs[i];
    const float *ub = uvs[j];
    float dx = b[0] - a[0];
    float dy = b[1] - a[1];
    float t = -(a[0] * plane[0] + a[1] * plane[1] + a[2] * plane[2] + plane[3]) / (dx * plane[0] + dy * plane[1]);
    float du = ub[0] - ua[0];
    float dv = ub[1] - ua[1];
    out[0] = a[0] + t * dx;
    out[1] = a[1] + t * dy;
    out[2] = a[2];
    out[3] = ua[0] + t * du;
    out[4] = ua[1] + t * dv;
    return t;
}

void ParticlePool::clampToRadius(const float *center, float *point, float radius) const {
    float dx = point[0] - center[0];
    float dy = point[1] - center[1];
    float dz = point[2] - center[2];
    float distance2 = dx * dx + dy * dy + dz * dz;
    if (radius * radius < distance2) {
        float scale = EeMath::rsqrt(radius, distance2);
        point[0] = center[0] + dx * scale;
        point[1] = center[1] + dy * scale;
        point[2] = center[2] + dz * scale;
    }
}

int ParticlePool::appendClipped(int from, int to, float *pos, float *uv, const float *exit, const float *entry,
                                const float (*corners)[3]) const {
    *pos++ = entry[0];
    *pos++ = entry[1];
    *pos++ = entry[2];
    *uv++ = entry[3];
    *uv++ = entry[4];
    *pos++ = exit[0];
    *pos++ = exit[1];
    *pos++ = exit[2];
    *uv++ = exit[3];
    *uv++ = exit[4];
    int count = 2;
    int k = (from + 1) & 3;
    to = (to + 1) & 3;
    while (k != to) {
        *pos++ = corners[k][0];
        *pos++ = corners[k][1];
        *pos++ = corners[k][2];
        *uv++ = uvs[k][0];
        *uv++ = uvs[k][1];
        k = (k + 1) & 3;
        count++;
    }
    return count;
}

// Rotate the last clipped vertex and its UVs into the third strip slot.
extern "C" void reorderParticleStrip(SpriteSorter *, int count, float *pos, float *uv) {
    if (count < 4) return;
    float *dst = pos + 3 * count;
    float *src = dst;
    float z = *--src, y = *--src, x = *--src;
    int i;
    for (i = 0; i < 3 * count - 9; ++i) *--dst = *--src;
    pos[6] = x;
    pos[7] = y;
    pos[8] = z;
    dst = uv + 2 * count;
    src = dst;
    y = *--src;
    x = *--src;
    for (i = 0; i < 2 * count - 6; ++i) *--dst = *--src;
    uv[4] = x;
    uv[5] = y;
}

static inline void swapEntries(SpriteDepth &a, SpriteDepth &b) {
    SpriteDepth entry;
    entry = a;
    a = b;
    b = entry;
}

void SpriteSorter::sortByDepth(SpriteDepth *entries, int first, int last) {
    if (last >= 0) {
        float pivot = entries[(first + last) >> 1].depth;
        int low = first;
        int high = last;
        for (;;) {
            while (entries[low].depth < pivot)
                ++low;
            while (entries[high].depth > pivot)
                --high;
            if (low >= high)
                break;
            swapEntries(entries[low], entries[high]);
            ++low;
            --high;
        }
        if (first < low - 1)
            sortByDepth(entries, first, low - 1);
        if (high + 1 < last)
            sortByDepth(entries, high + 1, last);
    }
}
