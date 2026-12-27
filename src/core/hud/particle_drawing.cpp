#include "core/graphics/ee_math.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/pgl.h"
#include "core/graphics/vram.h"
#include "core/hud/hud_texture.h"
#include "core/hud/particle.h"
#include "core/race/body_physics_settings.h"
#include "core/system/database_io.h"
#include "core/system/pdistd_heap.h"
#include "core/system/virtual_slot.h"
#include "core/system/vu0_random.h"
#include "gt3/compiler.h"
#include "core/system/rtti_runtime.h"

extern "C" {
void pglPushMatrix();
void pglPopMatrix();
void pglLoadIdentity();
void beginHudStrips();
void endHudStrips();
void projectParticle(float *, const float *);
void drawModelStrip(float *vertices, void *normals, void *colors, void *texCoords, int count);
void slot___tf15ParticleManager() __asm__("__tf15ParticleManager");
void slot_destroyParticlePool__FP12ParticlePooli() __asm__("destroyParticlePool__FP12ParticlePooli");
}

struct TrailRecord {
    TrailRecord *next;
    unsigned short flags;
    short speed;
    HudPoint position;
    float positionW;
    HudPoint velocity;
    float inverseMass;
    float radius;
    float plane[4];
    float remaining;
    float lifetime;
    int type;
};

void useStripTexture(PglTexture *texture);
void initializeTrail(unsigned long, float *, float *, float, float, float *, float, int);
float raceCosine(float angle);
float raceSine(float angle);

__asm__(".comm __ti15ParticleManager,8,8");
extern int particleManagerTypeInfoObj[2] __asm__("__ti15ParticleManager");

struct ParticleRenderer {
    ParticleTrail *pool, *active, *freeList;
    TexTable *textures;
};

struct ParticleImagePoolEntry {
    ParticleImagePoolEntry *next;
    unsigned short flags;
    unsigned char data[78];

    ParticleImagePoolEntry() : next(0) {}
};

struct ParticleImagePool {
    ParticleImagePoolEntry *particles;
    ParticleImagePoolEntry *active;
    ParticleImagePoolEntry *freeList;
    void *image;
    const void *dispatch;
};

struct ParticleStripUvData {
    float uv[4][2];
    char texturePath[24];
};

struct ParticlePoolDispatchData {
    VirtualSlot slots[2];
    char typeName[24];
};

struct SurfaceDebris {
    int count;
    unsigned int light, dark;
};

struct WheelContact {
    int wheel, surface;
    float position[3];
    float heading, camber;
    float plane[4];
    float travel[2];
    float groundSpeed, wheelSpeed;
};

extern __attribute__((aligned(16))) const ParticleStripUvData particleStripUV = {
    {
        { 0.0f, 0.0f },
        { 1.0f, 0.0f },
        { 0.0f, 1.0f },
        { 1.0f, 1.0f },
    },
    "race/particle.img",
};

extern __attribute__((aligned(8))) const ParticlePoolDispatchData particlePoolDispatch = {
    {
        VIRTUAL_SLOT(__tf15ParticleManager),
        VIRTUAL_SLOT(destroyParticlePool__FP12ParticlePooli),
    },
    "15ParticleManager",
};

static const SurfaceDebris surfaceDebris[7] = {
    { 0, 0x30404040, 0x20303030 },
    { 1, 0x40808080, 0x40404040 },
    { 1, 0x40208020, 0x40000000 },
    { 7, 0x506080b0, 0x505d7a96 },
    { 7, 0x506080b0, 0x505d7a96 },
    { 8, 0x506080b0, 0x505d7a96 },
    { 5, 0x50ff0000, 0x50ffffff },
};

void drawParticleSegment(float *start, float *end, float width, unsigned int color);
unsigned int particleTrailColor(ParticleTrail *trail);
ee_u64 allocParticleNode(unsigned int param_0);

extern "C" void initializeTrail__FUlPfT1ffT1fi(TrailRecord *trail, float *position, float *velocity, float mass,
                                                float radius, float *plane, float lifetime, int type) {
    trail->type = type;
    trail->flags = 0;
    trail->position.x = position[0];
    trail->position.y = position[1];
    trail->position.z = position[2];
    trail->positionW = 1.0f;
    trail->velocity.x = velocity[0];
    trail->velocity.y = velocity[1];
    trail->velocity.z = velocity[2];
    trail->inverseMass = 1.0f / mass;
    trail->radius = radius;
    trail->plane[0] = plane[0];
    trail->plane[1] = plane[1];
    trail->plane[2] = plane[2];
    trail->plane[3] = plane[3];
    trail->lifetime = trail->remaining = lifetime;
    int speed = static_cast<int>(EeMath::sqrt(velocity[0] * velocity[0] + velocity[1] * velocity[1] +
                                              velocity[2] * velocity[2]) * 1024.0f);
    if (speed <= 32767)
        trail->speed = speed;
    else
        trail->speed = 32767;
}

// Velocity lost to air drag along one axis, which grows with the square of the speed.
static inline float dragChange(float drag, float velocity) {
    float change = drag * velocity * velocity;
    if (velocity < 0.0f) change = -change;
    return change;
}

static inline float fallChange(float drag, float velocity, float fall) {
    float change = drag * velocity * velocity;
    if (velocity < 0.0f) return -change - fall;
    return change - fall;
}

// Moves a particle for one step and bounces it off its ground plane.
// Returns zero once its lifetime has run out.
int Particle::update(float delta, void *context) {
    if (context) deactivate();
    remaining -= delta;
    if (remaining < 0.0f) return 0;

    BodyPhysicsSettings &settings = bodyPhysicsSettings;
    float impulse = inverseMass * delta;
    float drag = -radius * radius * settings.drag * impulse;
    position[0] += velocity[0] * delta;
    position[1] += velocity[1] * delta;
    position[2] += velocity[2] * delta;
    float age = lifetime - remaining;
    float changeX = dragChange(drag, velocity[0]);
    float changeY = fallChange(drag, velocity[1], settings.gravity * delta);
    float changeZ = dragChange(drag, velocity[2]);
    if (settings.liftStart < age && age < settings.liftEnd) {
        if (vu0Random() < settings.liftChance)
            changeY += settings.liftScale * speed * (1.0f / 1024.0f) * impulse;
    }
    velocity[0] += changeX;
    velocity[1] += changeY;
    velocity[2] += changeZ;

    float depth = position[0] * plane[0] + position[1] * plane[1] + position[2] * plane[2] + plane[3];
    if (depth < 0.0f) {
        remaining *= settings.bounceLifetime;
        float approach = velocity[0] * plane[0] + velocity[1] * plane[1] + velocity[2] * plane[2];
        position[0] -= depth * plane[0];
        position[1] -= depth * plane[1];
        position[2] -= depth * plane[2];

        // The part of the velocity into the plane, taken out to leave the slide along it.
        float x = approach * plane[0];
        float y = approach * plane[1];
        float z = approach * plane[2];
        float slideX = velocity[0] - x;
        float slideY = velocity[1] - y;
        float slideZ = velocity[2] - z;

        // The rebound; friction in proportion to the impact then slows the slide.
        x = -settings.restitution * velocity[0];
        y = -settings.restitution * velocity[1];
        z = -settings.restitution * velocity[2];
        float grip = 1.0f - EeMath::rsqrt(2.0f * settings.restitution * settings.friction * approach,
                                          slideX * slideX + slideY * slideY + slideZ * slideZ);
        if (grip < 0.0f) {
            velocity[0] = x;
            velocity[1] = y;
            velocity[2] = z;
        } else {
            slideX *= grip;
            slideY *= grip;
            slideZ *= grip;
            velocity[0] = slideX + x;
            velocity[1] = slideY + y;
            velocity[2] = slideZ + z;
        }
    }
    return 1;
}

void drawVisibleLine(const float *start, const float *end) {
    int nearStart = start[2] < -0.1f;
    int nearEnd = end[2] < -0.1f;
    if (nearStart && nearEnd)
        pglDrawLine(start, end);
}

void drawParticleSegment(float *start, float *end, float width, unsigned int color) {
    unsigned int *colors = (unsigned int *)allocateHudVertices(1);
    float *vertices = allocateHudVertices(3);
    float x0 = start[0], y0 = start[1], z0 = start[2];
    float x1 = end[0], y1 = end[1], z1 = end[2];
    float dx = x1 - x0, dy = y1 - y0;
    float length2 = dx * dx + dy * dy;
    colors[0] = color;
    colors[1] = color;
    colors[2] = color;
    colors[3] = color;
    if (length2 == 0.0f) {
        vertices[0] = x0 + width;
        vertices[1] = y0 + width;
        vertices[2] = z0;
        vertices[3] = x0 - width;
        vertices[4] = y0 + width;
        vertices[5] = z0;
        vertices[6] = x0 + width;
        vertices[7] = y0 - width;
        vertices[8] = z0;
        vertices[9] = x0 - width;
        vertices[10] = y0 - width;
        vertices[11] = z0;
    } else {
        float scale = EeMath::rsqrt(width, length2);
        dx *= scale;
        dy *= scale;
        vertices[0] = x0 - dx - dy;
        vertices[1] = y0 - dy + dx;
        vertices[2] = z0;
        vertices[3] = x0 - dx + dy;
        vertices[4] = y0 - dy - dx;
        vertices[5] = z0;
        vertices[6] = x1 + dx - dy;
        vertices[7] = y1 + dy + dx;
        vertices[8] = z1;
        vertices[9] = x1 + dx + dy;
        vertices[10] = y1 + dy - dx;
        vertices[11] = z1;
    }
    drawModelStrip(vertices, 0, colors, const_cast<float (*)[2]>(particleStripUV.uv), 4);
}

void drawParticleTrail(ParticleTrail *trail) {
    float screen[4];
    projectParticle(screen, trail->position);
    if (trail->flags & 1) {
        pglPushMatrix();
        pglLoadIdentity();
        drawParticleSegment(trail->previous, screen, trail->radius, particleTrailColor(trail));
        pglPopMatrix();
    } else {
        trail->flags |= 1;
    }
    trail->previous[0] = screen[0];
    trail->previous[1] = screen[1];
    trail->previous[2] = screen[2];
}

unsigned int packParticleColor(float r, float g, float b, float a) {
    unsigned int red = int(r * 127.5f);
    unsigned int alpha = int(a * 127.5f);
    unsigned int blue = int(b * 127.5f);
    unsigned int green = int(g * 127.5f);
    return red | (green << 8) | (blue << 16) | (alpha << 24);
}

unsigned int particleTrailColor(ParticleTrail *trail) {
    float remaining = trail->remaining;
    BodyPhysicsSettings &settings = bodyPhysicsSettings;
    TrailColorKey *colors = settings.colors;
    for (int i = 0; i < 4; ++i) {
        if (settings.colors[i].remaining < remaining) {
            if (i == 0) {
                unsigned int red = int(settings.colors[0].r * 127.5f);
                unsigned int alpha = int(colors[0].a * 127.5f);
                unsigned int blue = int(colors[0].b * 127.5f);
                unsigned int green = int(colors[0].g * 127.5f);
                return red | (green << 8) | (blue << 16) | (alpha << 24);
            }
            const TrailColorKey &a = settings.colors[i - 1];
            const TrailColorKey &b = settings.colors[i];
            float t = (settings.colors[i - 1].remaining - remaining) /
                      (settings.colors[i - 1].remaining - settings.colors[i].remaining);
            float u = 1.0f - t;
            return packParticleColor(a.r * u + b.r * t, a.g * u + b.g * t,
                                     a.b * u + b.b * t, a.a * u + b.a * t);
        }
    }
    return 0;
}

void Particle::deactivate() {
    flags &= ~1;
}

ParticleImagePool *constructParticlePool(ParticleImagePool *pool) {
    pool->dispatch = &particlePoolDispatch;
    pool->particles = new ParticleImagePoolEntry[128];
    pool->image = readDatabaseFile(particleStripUV.texturePath, 0, 0, 1, &databaseIoContext);
    relocateTexture(pool->image);
    reinterpret_cast<ParticleManager *>(pool)->reset();
    return pool;
}

void destroyParticlePool(ParticleImagePool *pool, int flags)
    __asm__("destroyParticlePool__FP12ParticlePooli");

void destroyParticlePool(ParticleImagePool *pool, int flags) {
    pool->dispatch = &particlePoolDispatch;
    pdistd::free(pool->image);
    delete[] reinterpret_cast<unsigned char *>(pool->particles);
    if (flags & 1) __builtin_delete(pool);
}

void ParticleManager::reset() {
    active = 0;
    freeList = pool;
    for (int i = 0; i < 127; ++i)
        pool[i].next = &pool[i] + 1;
    pool[127].next = 0;
}

void emitParticleTrail(ParticleRenderer *renderer, float *position, float *velocity,
                       float mass, float radius, float *plane, float lifetime, int type) {
    unsigned long p = allocParticleNode((unsigned int)renderer);
    if (p)
        initializeTrail(p, position, velocity, mass, radius, plane, lifetime, type);
}

void emitDebris(ParticleRenderer *renderer, WheelContact *contact) {
    float slip = (contact->wheelSpeed - contact->groundSpeed) * (vu0Random() * 0.45f + 0.5f);
    float speed = slip;
    if (speed < 0.0f) speed = -speed;
    if (speed < 2.0f) return;
    for (int i = 0; i < surfaceDebris[contact->surface].count; ++i) {
        unsigned long particle = allocParticleNode((unsigned int)renderer);
        if (!particle) return;
        float velocity[3], position[3];
        float heading = contact->heading + vu0Random() * 0.5235984f + (-0.2617992f);
        float s = raceSine(heading), c = raceCosine(heading);
        float horizontal = contact->plane[0] * c + contact->plane[2] * s;
        float vertical = contact->plane[1];
        float scale = EeMath::rsqrt(1.0f, horizontal * horizontal + vertical * vertical);
        horizontal *= scale;
        vertical *= scale;
        float angle = vu0Random() * 0.2617991f + (-1.4835286f);
        if (slip < 0.0f) angle = -angle;
        float sa = raceSine(angle), ca = raceCosine(angle);
        float lateral = sa * horizontal - ca * vertical;
        velocity[0] = lateral * c * speed;
        velocity[1] = (ca * horizontal + sa * vertical) * speed;
        velocity[2] = lateral * s * speed;
        position[0] = contact->position[0] + (vu0Random() - 0.5f) * 0.2f;
        position[1] = contact->position[1] + (vu0Random() - 0.5f) * 0.2f;
        position[2] = contact->position[2] + (vu0Random() - 0.5f) * 0.2f;
        float radius = vu0Random() * 0.02f;
        float mass = radius * radius * radius * 1000.0f;
        unsigned int a = surfaceDebris[contact->surface].light;
        unsigned int b = surfaceDebris[contact->surface].dark;
        int t = int(vu0Random() * 255.0f);
        int u = 255 - t;
        unsigned int rb = ((a & 0xff00ff) * t + (b & 0xff00ff) * u) >> 8;
        unsigned int g = ((a & 0xff00) * t + (b & 0xff00) * u) >> 8;
        unsigned int color = (rb & 0xff00ff) | (g & 0xff00) | (a & 0xff000000);
        initializeTrail(particle, position, velocity, mass, radius, contact->plane, 1.5f, color);
    }
}

void emitSparks(ParticleRenderer *renderer, float *position, float *direction, float *plane, int count) {
    float speed = EeMath::sqrt(direction[0] * direction[0] + direction[2] * direction[2]);
    for (int i = 0; i < count; ++i) {
        unsigned long particle = allocParticleNode((unsigned int)renderer);
        if (!particle) return;
        float velocity[3];
        float angle = (vu0Random() - 0.5f) * 0.017453292f * bodyPhysicsSettings.spread;
        float scale = vu0Random() * (bodyPhysicsSettings.maxSpeed - bodyPhysicsSettings.minSpeed)
                     + bodyPhysicsSettings.minSpeed;
        float c = raceCosine(angle) * scale;
        float s = raceSine(angle) * scale;
        velocity[0] = s * direction[0] - c * direction[2];
        velocity[1] = direction[1]
                    + ((vu0Random() + vu0Random()) * 0.5f - 0.5f) * speed * bodyPhysicsSettings.verticalSpread;
        velocity[2] = c * direction[0] + s * direction[2];
        float radius = vu0Random() * (bodyPhysicsSettings.maxRadius - bodyPhysicsSettings.minRadius)
                     + bodyPhysicsSettings.minRadius;
        float mass = radius * radius * radius * bodyPhysicsSettings.density;
        float lifetime = vu0Random() * (bodyPhysicsSettings.maxLifetime - bodyPhysicsSettings.minLifetime)
                     + bodyPhysicsSettings.minLifetime;
        initializeTrail(particle, position, velocity, mass, radius, plane, lifetime, 0xff229eff);
    }
}

ee_u64 allocParticleNode(unsigned int param_0) {
    ParticleRenderer *renderer = reinterpret_cast<ParticleRenderer *>(param_0);
    Particle *node = static_cast<Particle *>(renderer->freeList);
    if (!node) {
        return 0;
    }
    renderer->freeList = node->next;
    node->next = static_cast<Particle *>(renderer->active);
    renderer->active = node;
    return reinterpret_cast<int>(node);
}

void ParticleManager::recycle(Particle *particle, Particle *previous) {
    if (previous)
        previous->next = particle->next;
    else
        active = particle->next;
    particle->next = freeList;
    freeList = particle;
}

void ParticleManager::update(void *context, float delta) {
    Particle *previous = 0;
    Particle *particle = active;
    while (particle) {
        Particle *next = particle->next;
        if (!particle->update(delta, context))
            recycle(particle, previous);
        else
            previous = particle;
        particle = next;
    }
}

void drawParticleTrails(ParticleRenderer *renderer) {
    if (!renderer->active) return;
    gVramPool.uploadTexTable(renderer->textures);
    useStripTexture(renderer->textures->entries);
    pglEnable(5);
    pglEnable(6);
    pglEnable(2);
    pglDisable(15);
    pglDepthMask(0);
    pglAlphaFunc(104, 1.0f);
    beginHudStrips();
    for (ParticleTrail *p = renderer->active; p; p = p->next)
        drawParticleTrail(p);
    pglPushMatrix();
    pglLoadIdentity();
    endHudStrips();
    pglPopMatrix();
    pglDepthMask(1);
    pglEnable(15);
    pglDisable(2);
}

void ParticleManager::deactivateAll() {
    for (Particle *particle = active; particle; particle = particle->next)
        particle->deactivate();
}

extern "C" void *particleManagerTypeInfo() __asm__("__tf15ParticleManager");
extern "C" void *particleManagerTypeInfo() {
    if (!particleManagerTypeInfoObj[0])
        __rtti_user(particleManagerTypeInfoObj, particlePoolDispatch.typeName);
    return particleManagerTypeInfoObj;
}
