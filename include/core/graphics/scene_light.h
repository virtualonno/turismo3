#ifndef CORE_GRAPHICS_SCENE_LIGHT_H
#define CORE_GRAPHICS_SCENE_LIGHT_H

class FlareClass;
struct FlareProfile;
struct SceneVector;
struct SceneEmitter;
struct FlareSource;

struct SceneFog {
    float color[4];
    float start, end;
    void apply(float scale);
};

struct SceneLight {
    float position[4];
    float colors[12];
    float parameters[4];
};

// The first parameter is the radius of the glow, the last the exponent of the cone's falloff.
struct BlendedSceneLight : SceneLight {
    float cutoff, constantFalloff, linearFalloff, squaredFalloff;
    float tint[4], glow[4];
};

struct SceneFlareSettings {
    float rgb[3], scale;
    float size, u, v, power;
    float r, g, b, a, intensity, period;
    unsigned char settingsTail[8];
};

struct SceneLightBlock {
    unsigned header[4];
    int lightMask;
    unsigned char maskTail[12];
    float extent, planeScale;
    float skyYaw;
    unsigned char skyYawTail[12];
    float plane[4];
    float skyPitch;
    float sampleValue;
    float boundsThreshold;
    float detailDistance;
    float planeAlpha;
    float planeAlphaPad;
    SceneFog fog;
    unsigned char fogTail[176 - 120];
    int emitterCount;
    float bounds[6];
    unsigned boundsPad;
    BlendedSceneLight blended[4];
    unsigned char blendedTail[2496 - 720];
    float sourceColor[3], sourceX, sourceSize, sourceRadius, sourceAlpha;
    float sourceElevation, sourceAzimuth;
    int sourceMode;
    float sourceY, sourceYPad;
    SceneFlareSettings profile;
    unsigned char profileTail[2656 - 2608];
    float fogColor[4];
    float elevation, azimuth, directionScale;
    unsigned char directionTail[2736 - 2684];
    float fogNear, diffuseFade, fogFar, diffuseBlend;
    float specularFade, specularBlend, ambientFade, ambientBlend;
    SceneLight lights[4];
    unsigned char lightsTail[3104 - 3088];
    // The shadow map: its alpha test, its size, and how often it is blurred onto itself.
    int shadowAlphaTest, shadowWidth, shadowHeight, shadowPasses;
    unsigned char shadowParamsTail[3136 - 3120];
    SceneFog shadowFog;
    unsigned char shadowFogTail[3168 - 3160];
    SceneFlareSettings layers[8];
    float flareColor[3], flareIntensity;
    float flareParams[4];
    unsigned char flareTail[3776 - 3712];
    float viewParams[2];
    unsigned char viewTail[40];
    float ambientColor[4];
    unsigned char blockTail[3920 - 3840];

    int maskBits(int bits) const { return lightMask & bits; }
    void disableAllLights();
    void applyClipPlane();
    void applyFogPlane(float t, float scale);
    void applyFlareLight(FlareClass *flare);
    void apply();
    void applyView();
    void applyLights();
    void applyEmitter(SceneEmitter *emitter);
    void applySource(FlareSource *source);
    void finishFlare(FlareClass *flare);
    void applyBlendedLights(float t, float scale);
    int applyAlpha();
    void applyDirection();
    void applyProfile(FlareProfile *flare);
    void applyLayers(FlareClass *flare);
    void save(const char *path);
    int load(const char *path);
};

void setFlareProfile(FlareProfile *, float, float, float, float, float, float,
                     float, float, float, float, float);
void sceneAngles(const SceneVector *direction, float *elevation, float *azimuth);
void sceneDirection(SceneVector *out, float elevation, float azimuth);
void blendLightColor(float *dst, const float *src, float a, float b, float c, float d, float scale);
void setPglReflectionScale(float, float);
float raceSine(float);
float raceCosine(float);

#endif
