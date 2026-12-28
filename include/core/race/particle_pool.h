#ifndef CORE_RACE_PARTICLE_POOL_H
#define CORE_RACE_PARTICLE_POOL_H

struct ParticleKind {
    float color[3];
    float threshold;
    float size;
    float grow;
    float spin;
    float turn;
    float shrink;
    float shrinkTail[2];
    float gravity;
    float fade;
    float fadeTail[3];
    unsigned int interval;
};

struct ParticleSettings {
    unsigned char scenePrefix[0x4d0];
    ParticleKind kinds[16];
    float tint;
};

struct ParticleEmitter {
    unsigned int flags;
    int type;
    float position[3];
    float f_14;
    float shade;
    float ground[4];
    float intensity;
};

struct ParticleEntry {
    short next;
    unsigned char type;
    unsigned char group;
    unsigned int color;
    float size;
    float scale;
    float age;
    float angle;
    float spin;
    unsigned short life;
    unsigned char alpha;
    unsigned char frame;
    float position[3];
    float groundHeight;
    float ground[4];
};

struct ParticlePool {
    ParticleEntry *buffer;
    short activeHead;
    short freeHead;
    int buckets[11];
    int count;
    const ParticleSettings *settings;
    const float (*uvs)[2];
    const float (*vertices)[3];
    const float *plane;

    ParticlePool();
    ~ParticlePool();
    void reset();
    void setCount(int n);
    void setSettings(const ParticleSettings *value) { settings = value; }
    void emit(const ParticleEmitter *emitter);
    int findOldest();
    void projectToPlane(float *out, const float *in) const;
    float clipEdge(float *out, int i) const;
    void clampToRadius(const float *center, float *point, float radius) const;
    int appendClipped(int from, int to, float *pos, float *uv, const float *exit, const float *entry,
                      const float (*corners)[3]) const;
};

#endif
