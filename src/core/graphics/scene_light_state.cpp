#include "core/graphics/ee_math.h"
#include "core/graphics/scene_light.h"
#include "core/graphics/flare.h"
#include "core/graphics/pgl.h"
#include "core/system/host_file.h"
#include "core/system/unit_arena_64.h"
#include <new>

extern "C" {
void pglSetPlane(float x, float y, float z, float w);
void pglSetTint(float red, float green, float blue, float alpha);
void pglSetAmbient(int parameter, const float *value);
void pglLightParameter(int light, int property, const float *value);
void projectModelDirection(float x, float y, float z);
}

void setSceneAxes(float upX, float upY, float upZ, float x, float y, float z);
void setSceneFogRange(float start, float end);
void setSceneFogColor(float, float, float);
void configureSceneEmitter(SceneEmitter *emitter, float size, float radius, float height, float range, float drift, float fall);
float sceneAtan2(float y, float x);

static float sceneAmbient[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
static float sceneAmbientDirection[4] = { 0.0f, 2.0f, 0.0f, 1.0f };

/* A car's lighting ramp; the shade runs between its two end levels. */
struct LightRampLevels {
    unsigned char pad00[2736];
    float bright;
    unsigned char padab4[4];
    float dark;
};

extern "C" void relocateSceneLights(void *) {
}

extern "C" void initCourseLightsNoop(void) {
}

void SceneLightBlock::disableAllLights() {
    pglDisable(101);
    pglDisable(102);
    pglDisable(103);
    pglDisable(104);
}

extern "C" void updateCourseLightsNoop(void) {
}

void SceneLightBlock::apply() {
    applyLights();
    applyDirection();
    fog.apply(1.0f);
    applyView();
}

void SceneLightBlock::applyView() {
    setSceneAxes(0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f);
    setPglReflectionScale(viewParams[0], viewParams[1]);
}

void SceneFog::apply(float scale) {
    setSceneFogRange(start * scale, end);
    setSceneFogColor(color[0], color[1], color[2]);
}

void SceneLightBlock::applyClipPlane() {
    pglSetTint(0.0f, 0.0f, 0.0f, 0.0f);
    float s = planeScale;
    pglSetPlane(plane[0] * s, plane[1] * s, plane[2] * s, plane[3] * s);
}

void SceneLightBlock::applyLights() {
    pglSetAmbient(0, sceneAmbient);
    pglSetAmbient(3, sceneAmbientDirection);
    int slot = 101;
    for (int i = 0; i < 4; ++i, ++slot) {
        if ((lightMask >> (i + 11)) & 1) {
            pglEnable(slot);
            pglLightParameter(slot, 13, lights[i].position);
            pglLightParameter(slot, 0, lights[i].colors + 0);
            pglLightParameter(slot, 1, lights[i].colors + 4);
            pglLightParameter(slot, 4, lights[i].colors + 8);
        } else pglDisable(slot);
    }
}

void blendLightColor(float *dst, const float *src, float a, float b, float c, float d, float scale) {
    float one = 1.0f;
    float invD = one - d;
    float k = one - (one - a) * b;
    float weighted = k * d;
    weighted *= c;
    k = weighted + invD;
    k *= scale;
    float *out = dst;
    const float *in = src;
    for (int i = 2; i >= 0; --i) *out++ = *in++ * k;
    dst[3] = src[3];
}

void SceneLightBlock::applyBlendedLights(float t, float scale) {
    float color[4];
    float invDiffuseFade = 1.0f - diffuseFade;
    float invAmbientFade = 1.0f - ambientFade;
    float invSpecularFade = 1.0f - specularFade;
    float invDiffuseBlend = 1.0f - diffuseBlend;
    float invAmbientBlend = 1.0f - ambientBlend;
    float invSpecularBlend = 1.0f - specularBlend;
    int slot = 101;
    for (int i = 0; i < 4; ++i, ++slot) {
        if ((lightMask >> i) & 1) {
            pglEnable(slot);
            pglLightParameter(slot, 13, blended[i].position);
            blendLightColor(color, blended[i].colors, t, invAmbientFade, scale, invAmbientBlend, 1.0f);
            pglLightParameter(slot, 0, color);
            blendLightColor(color, blended[i].colors + 4, t, invDiffuseFade, scale, invDiffuseBlend, 1.0f);
            pglLightParameter(slot, 1, color);
            blendLightColor(color, blended[i].colors + 8, t, invSpecularFade, scale, invSpecularBlend, 1.0f);
            pglLightParameter(slot, 4, color);
        } else pglDisable(slot);
    }
}

float rampLightLevel(unsigned int ramp, float shade, float gain) {
    LightRampLevels *levels = (LightRampLevels *)ramp;
    float dark = levels->dark;
    return (shade * (levels->bright - dark) + dark) * gain;
}

void SceneLightBlock::applyFogPlane(float t, float scale) {
    float nearVal = fogNear;
    float farVal = fogFar;
    float factor = (nearVal - farVal) * t + farVal;
    factor *= scale;
    float alpha = fogColor[3];
    pglSetPlane(1.0f, 1.0f, 1.0f, factor * alpha);
    pglSetTint(fogColor[0], fogColor[1], fogColor[2], 0.0f);
}

int SceneLightBlock::applyAlpha() {
    if (!planeAlpha) return 0;
    pglSetPlane(1.0f, 1.0f, 1.0f, planeAlpha);
    pglSetTint(0.0f, 0.0f, 0.0f, 0.0f);
    return 1;
}

void SceneLightBlock::applyEmitter(SceneEmitter *emitter) {
    configureSceneEmitter(emitter, bounds[0], bounds[1], bounds[2], bounds[3], bounds[4], bounds[5]);
}

void sceneDirection(SceneVector *out, float elevation, float azimuth) {
    float phi = azimuth;
    float theta = -elevation * 3.1415927f / 180.0f;
    float ce = raceCosine(theta);
    float se = raceSine(theta);
    phi = -phi * 3.1415927f / 180.0f;
    float ca = raceCosine(phi);
    float sa = raceSine(phi);
    out->x = ca * se;
    out->y = -ce;
    out->z = sa * se;
}

void sceneAngles(const SceneVector *direction, float *elevation, float *azimuth) {
    float x = direction->x, z = direction->z;
    float radius = EeMath::sqrt(x * x + z * z);
    const float degrees = 180.0f / 3.1415927f;
    *azimuth = -sceneAtan2(x, z) * degrees;
    *elevation = sceneAtan2(direction->y, radius) * degrees;
}

void SceneLightBlock::applySource(FlareSource *source) {
    if (lightMask & 0x400) {
        SceneVector pos;
        sceneDirection(&pos, sourceElevation, sourceAzimuth);
        float scale = extent * 0.5f;
        pos.x *= scale;
        pos.y *= scale;
        pos.z *= scale;
        source->mode = sourceMode;
        setFlareSource(source, &pos, sourceX, sourceY, sourceSize * scale,
                       sourceColor[0], sourceColor[1], sourceColor[2]);
    }
}

void SceneLightBlock::finishFlare(FlareClass *flare) {
    if (lightMask & 0x400) {
        SceneVector pos;
        sceneDirection(&pos, sourceElevation, sourceAzimuth);
        pos.x *= 10.0f;
        pos.y *= 10.0f;
        pos.z *= 10.0f;
        finishFlarePass(flare, &pos, sourceColor[0], sourceColor[1], sourceColor[2],
                        sourceAlpha, sourceRadius * 10.0f);
    }
}

void SceneLightBlock::applyDirection() {
    SceneVector dir;
    sceneDirection(&dir, elevation, azimuth);
    projectModelDirection(dir.x * directionScale, dir.y * directionScale, dir.z * directionScale);
}

void SceneLightBlock::applyProfile(FlareProfile *flare) {
    setFlareProfile(flare, profile.rgb[0] * profile.scale, profile.rgb[1] * profile.scale,
                    profile.rgb[2] * profile.scale,
                    profile.size, profile.u, profile.v, profile.power, profile.r, profile.g, profile.b, profile.a);
}

void SceneLightBlock::applyLayers(FlareClass *flare) {
    for (int i = 0; i < 8; ++i) {
        flare->setLayer(i, layers[i].rgb[0] * layers[i].scale, layers[i].rgb[1] * layers[i].scale,
                        layers[i].rgb[2] * layers[i].scale,
                        layers[i].size, layers[i].u, layers[i].v, layers[i].power,
                        layers[i].r, layers[i].g, layers[i].b, layers[i].a, layers[i].intensity, layers[i].period);
    }
}

void SceneLightBlock::applyFlareLight(FlareClass *flare) {
    float s = flareIntensity;
    flare->configure(flareColor[0] * s, flareColor[1] * s, flareColor[2] * s,
                     flareParams[0], flareParams[1], flareParams[2], flareParams[3]);
}

void SceneLightBlock::save(const char *path) {
    struct File {
        SceneLightBlock block;
        unsigned char reserved[1024];
    } file;
    int i = sizeof(file) - 1;
    char *end = (char *)&file + i;
    for (; i >= 0; --i) *end-- = 0;
    file.block = *this;
    writeHostFile(path, &file, sizeof(file));
}

int SceneLightBlock::load(const char *path) {
    return readHostFile(path, this, 0, 0) != 0;
}
