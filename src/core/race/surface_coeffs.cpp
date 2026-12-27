struct SurfaceCoeffSpec {
    unsigned char size100;
    unsigned char grow10;
    unsigned char spin100;
    unsigned char turn;
    unsigned char shrink100;
    unsigned char gravity100;
    unsigned char fade100;
    unsigned char interval;
};

// ParticleKind fields starting from threshold (+0x0c in ParticleKind, +0x4dc in ParticleSettings).
struct SurfaceParticleParams {
    float threshold;
    float size;
    float grow;
    float spin;
    float turn;
    float shrink;
    unsigned char pad18[0x20 - 0x18];
    float gravity;
    float fade;
    unsigned char pad28[0x34 - 0x28];
    int interval;
    unsigned char pad38[0x44 - 0x38];
};

struct SurfaceOwner {
    unsigned char pad00[0x80];
    unsigned char *surfaceBase;
};

struct SurfaceHolder {
    SurfaceOwner *owner;
};

SurfaceCoeffSpec surfaceCoeffTable[16] = {
    { 30, 24, 90, 114, 60, 0, 100, 0 },
    { 50, 20, 20, 30, 30, 0, 100, 60 },
    { 60, 26, 15, 30, 10, 0, 100, 60 },
    { 60, 27, 15, 30, 10, 0, 100, 60 },
    { 70, 30, 15, 30, 10, 0, 100, 32 },
    { 100, 32, 126, 246, 4, 51, 100, 6 },
};

void initSurfaceCoeffs(SurfaceHolder *holder) {
    SurfaceParticleParams *dst = (SurfaceParticleParams *)(holder->owner->surfaceBase + 0x4dc);
    for (int i = 0; i < 11; ++i) {
        if (dst[i].threshold < 0.01f) {
            dst[i].threshold = 1.0f;
        }
        dst[i].size = (float)surfaceCoeffTable[i].size100 * 0.01f;
        dst[i].grow = (float)surfaceCoeffTable[i].grow10 * 0.1f;
        dst[i].spin = (float)surfaceCoeffTable[i].spin100 * 0.01f;
        dst[i].turn = (float)surfaceCoeffTable[i].turn;
        dst[i].shrink = (float)surfaceCoeffTable[i].shrink100 * 0.01f;
        dst[i].gravity = (float)surfaceCoeffTable[i].gravity100 * 0.01f;
        dst[i].fade = (float)surfaceCoeffTable[i].fade100 * 0.01f;
        dst[i].interval = surfaceCoeffTable[i].interval;
    }
}
