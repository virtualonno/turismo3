#include <new>
#include "ee_hw.h"
#include "core/graphics/scene_light.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/surface.h"
#include "core/hud/hud_texture.h"
#include "core/race/course_resource.h"
#include "core/race/map_car.h"
#include "core/system/unit_arena_64.h"

struct CarLightSpot {
    float position[4], color[4];
    float intensity, radius;
};

struct TintedCar {
    enum { LightCapacity = 4, SpotCapacity = 6 };

    SceneLight lights[LightCapacity];
    CarLightSpot spots[SpotCapacity];
    int lightCount, spotCount, localLighting;
    SceneLightBlock *ramp;
    float shade, gain;
};

namespace pdistd {
float powf(float x, float y);
}

extern float carLightLevel;
void setCarModelTint(float r, float g, float b, float a);
float rampLightLevel(unsigned ramp, float shade, float gain);
float pglCosDegrees(float angle);
extern "C" {
void pglSetAmbient(int parameter, const float *value);
void pglLightParameter(int light, int property, const float *value);
void projectModelDirection(float x, float y, float z);
void beginHudStrips();
void endHudStrips();
void drawModelStrip(float *, void *, unsigned int *, float (*)[2], int);
}

// The lights that may reach a car: those from a few before its place on the course onwards.
enum { SearchedLights = 9, LightsBehind = 4 };

#define SET_VECTOR(vector, first, x, y, z, w) \
    do {                                      \
        (vector)[(first)] = (x);              \
        (vector)[(first) + 1] = (y);          \
        (vector)[(first) + 2] = (z);          \
        (vector)[(first) + 3] = (w);          \
    } while (0)

#define SWAP(Type, a, b)  \
    do {                  \
        Type swapped;     \
        swapped = (a);    \
        (a) = (b);        \
        (b) = swapped;    \
    } while (0)

// A course light as seen from a car. The direction is only filled in for lights with a position.
struct CourseLightSample {
    CourseLight *light;
    float strength;
    float x, y, z;
};

// Lights a car from the course lights around it, or evenly where the course has none of its own.
extern "C" void prepareCarLighting(TintedCar *car, CourseResource *course, MapCar *body, float t) {
    SceneLightBlock *ramp = course->lights;
    CourseInfo *info = static_cast<CourseInfo *>(course->trackState);
    car->ramp = ramp;
    if (info->localLighting) {
        // Sample up to nine course lights starting four slots behind the car's contact index.
        CourseLightSample samples[SearchedLights];
        int count = 0;
        float x = body->positionX(t);
        float y = body->positionY(t);
        float z = body->positionZ(t);
        int total = info->lightCount;
        int index = (short)body->contacts[0].indices[0];
        index -= LightsBehind;
        if (index < 0) index += total;
        int i = total;
        if (i > SearchedLights) i = SearchedLights;
        for (; i > 0; --i, ++count) {
            CourseLight *light = &info->lights[index];
            int kind = light->kind;
            samples[count].light = light;
            if (light->local == 0.0f) {
                samples[count].strength = 1.0f;
            } else {
                float dx = light->position[0] - x;
                float dy = light->position[1] - y;
                float dz = light->position[2] - z;
                float squared = dx * dx + dy * dy + dz * dz;
                float inverse = EeMath::rsqrt(1.0f, squared);
                float distance = squared * inverse;
                dx *= inverse;
                dy *= inverse;
                dz *= inverse;
                float strength = 1.0f / (ramp->blended[kind].constantFalloff +
                                         ramp->blended[kind].linearFalloff * distance +
                                         ramp->blended[kind].squaredFalloff * squared);
                if (ramp->blended[kind].cutoff != 180.0f) {
                    float limit = pglCosDegrees(ramp->blended[kind].cutoff);
                    float cosine = dx * light->direction[0] + dy * light->direction[1] +
                                   dz * light->direction[2];
                    EE_MAX_S(cosine, cosine, 0.0f);
                    if (limit <= cosine)
                        strength *= pdistd::powf(cosine, ramp->blended[kind].parameters[3]);
                    else
                        strength = 0.0f;
                }
                samples[count].strength = strength;
                samples[count].x = dx;
                samples[count].y = dy;
                samples[count].z = dz;
            }
            if (++index >= total) index -= total;
        }

        // Sort candidates by attenuated intensity and promote the top four to hardware lights.
        for (i = count - 1; i > 0; --i) {
            for (int j = 0; j < i; ++j) {
                if (samples[j].strength < samples[j + 1].strength) {
                    SWAP(CourseLightSample, samples[j], samples[j + 1]);
                }
            }
        }

        car->lightCount = count > TintedCar::LightCapacity ? TintedCar::LightCapacity : count;
        for (i = 0; i < car->lightCount; ++i) {
            CourseLight *light = samples[i].light;
            int kind = light->kind;
            if (light->local == 0.0f) {
                SET_VECTOR(car->lights[i].position, 0,
                           light->position[0], light->position[1], light->position[2], 0.0f);
                SET_VECTOR(car->lights[i].colors, 0,
                           ramp->blended[kind].colors[0], ramp->blended[kind].colors[1],
                           ramp->blended[kind].colors[2], ramp->blended[kind].colors[3]);
                SET_VECTOR(car->lights[i].colors, 4,
                           ramp->blended[kind].colors[4], ramp->blended[kind].colors[5],
                           ramp->blended[kind].colors[6], ramp->blended[kind].colors[7]);
                SET_VECTOR(car->lights[i].colors, 8,
                           ramp->blended[kind].colors[8], ramp->blended[kind].colors[9],
                           ramp->blended[kind].colors[10], ramp->blended[kind].colors[11]);
                SET_VECTOR(car->lights[i].parameters, 0,
                           ramp->blended[kind].tint[0], ramp->blended[kind].tint[1],
                           ramp->blended[kind].tint[2], ramp->blended[kind].tint[3]);
            } else {
                float dx = samples[i].x;
                float dy = samples[i].y;
                float dz = samples[i].z;
                float strength = samples[i].strength;
                SET_VECTOR(car->lights[i].position, 0, dx, dy, dz, 0.0f);
                SET_VECTOR(car->lights[i].colors, 0,
                           ramp->blended[kind].colors[0] * strength, ramp->blended[kind].colors[1] * strength,
                           ramp->blended[kind].colors[2] * strength, ramp->blended[kind].colors[3] * strength);
                SET_VECTOR(car->lights[i].colors, 4,
                           ramp->blended[kind].colors[4] * strength, ramp->blended[kind].colors[5] * strength,
                           ramp->blended[kind].colors[6] * strength, ramp->blended[kind].colors[7] * strength);
                SET_VECTOR(car->lights[i].colors, 8,
                           ramp->blended[kind].colors[8] * strength, ramp->blended[kind].colors[9] * strength,
                           ramp->blended[kind].colors[10] * strength, ramp->blended[kind].colors[11] * strength);
                SET_VECTOR(car->lights[i].parameters, 0,
                           ramp->blended[kind].tint[0], ramp->blended[kind].tint[1],
                           ramp->blended[kind].tint[2], ramp->blended[kind].tint[3] * strength);
            }
        }

        // Collect up to six local point/spot lights for additive lens-glow sprites.
        car->spotCount = 0;
        for (i = 0; i < count && car->spotCount < TintedCar::SpotCapacity; ++i) {
            CourseLight *light = samples[i].light;
            int kind = light->kind;
            if (light->local != 0.0f) {
                car->spots[car->spotCount].intensity = EeMath::sqrt(samples[i].strength);
                car->spots[car->spotCount].radius = ramp->blended[kind].parameters[0];
                car->spots[car->spotCount].position[0] = light->position[0];
                car->spots[car->spotCount].position[1] = light->position[1];
                car->spots[car->spotCount].position[2] = light->position[2];
                car->spots[car->spotCount].position[3] = 1.0f;
                SET_VECTOR(car->spots[car->spotCount].color, 0,
                           ramp->blended[kind].glow[0], ramp->blended[kind].glow[1],
                           ramp->blended[kind].glow[2], ramp->blended[kind].glow[3]);
                ++car->spotCount;
            }
        }
        car->localLighting = 1;
    } else {
        // Courses without local lighting average the four wheel-contact shade and gain factors.
        car->lightCount = 1;
        car->localLighting = 0;
        float shade = 0.0f, gain = 0.0f;
        for (int i = 0; i < 4; ++i) {
            gain += body->contactScaleY(i, 0.0f);
            shade += body->contactScaleX(i, 0.0f);
        }
        car->gain = gain * 0.25f;
        car->shade = shade * 0.25f;
    }
}

void applyCarLights(TintedCar *car) {
    pglSetAmbient(0, car->ramp->ambientColor);
    if (car->localLighting) {
        int slot = 101;
        int i;
        for (i = 0; i < car->lightCount; ++i, ++slot) {
            pglEnable(slot);
            pglLightParameter(slot, 13, car->lights[i].position);
            pglLightParameter(slot, 0, car->lights[i].colors);
            pglLightParameter(slot, 1, car->lights[i].colors + 4);
            pglLightParameter(slot, 4, car->lights[i].colors + 8);
        }
        for (; i < 8; ++i, ++slot) pglDisable(slot);
    } else {
        car->ramp->applyBlendedLights(car->shade, car->gain);
    }
}

void applyCarLightTint(TintedCar *car);

void applyCarLight(TintedCar *car, int index) {
    if (car->localLighting) {
        float scale = -car->ramp->directionScale;
        projectModelDirection(car->lights[index].position[0] * scale,
                              car->lights[index].position[1] * scale,
                              car->lights[index].position[2] * scale);
        setCarModelTint(car->lights[index].parameters[0], car->lights[index].parameters[1],
                        car->lights[index].parameters[2], car->lights[index].parameters[3]);
        carLightLevel = 1.0f;
    } else {
        applyCarLightTint(car);
    }
}

void applyCarLightTint(TintedCar *car) {
    setCarModelTint(car->ramp->fogColor[0], car->ramp->fogColor[1],
                    car->ramp->fogColor[2], car->ramp->fogColor[3]);
    carLightLevel = rampLightLevel((unsigned)car->ramp, car->shade, car->gain);
}

void drawCarLightSpot(float *position, float *color, float intensity) {
    float px = position[0], py = position[1], z = position[2] + 1.0f;
    float scale = EeMath::rsqrt(1.0f, px * px + py * py + z * z);
    float x = px * scale;
    float y = py * scale;
    unsigned int center = pglPackColor(color[0], color[1], color[2], color[3] * intensity, 255.0f);
    unsigned int rim = pglPackColor(color[0], color[1], color[2], 0.0f, 255.0f);
    float *vertices = allocateHudVertices(16);
    unsigned int *colors = (unsigned int *)allocateHudVertices(6);
    float sine = -0.58778524f, cosine = 0.809017f;
    float dx = 0.0f, dy = position[3];
    float *v = vertices;
    unsigned int *rgba = colors;
    for (int i = 0; i < 10; ++i) {
        *v++ = x + dx;
        *v++ = y + dy;
        *v++ = 0.0f;
        *v++ = x;
        *v++ = y;
        *v++ = 0.0f;
        *rgba++ = rim;
        *rgba++ = center;
        float nextX = cosine * dx - sine * dy;
        float nextY = sine * dx + cosine * dy;
        dx = nextX;
        dy = nextY;
    }
    vertices[60] = x + dx;
    vertices[61] = y + dy;
    vertices[62] = 0.0f;
    colors[20] = rim;
    drawModelStrip(vertices, 0, colors, 0, 21);
}

struct CarLightView;
struct CarLightViewDispatch {
    unsigned char reserved[24];
    short adjustment;
    short padding;
    void (*transform)(CarLightView *);
};
struct CarLightView {
    const CarLightViewDispatch *dispatch;
    void apply() {
        dispatch->transform((CarLightView *)((char *)this + dispatch->adjustment));
    }
};

void drawCarLightMask(TintedCar *car, Surface *target, Surface *source, CarLightView *view) {
    float projected[6][4];
    int i;
    pglPushAttrib(0x8c7);
    pglMatrixMode(1);
    pglPushMatrix();
    pglLoadIdentity();
    pglOrtho(-0.9f, 0.9f, -0.9f, 0.9f, -1.0f, 1.0f);
    pglMatrixMode(0);
    pglPushMatrix();
    pglLoadIdentity();
    scaleModel(-1.0f, 1.0f, -1.0f);
    view->apply();
    source->bindRead();
    target->bindDraw();
    pglBlendBuffers(4, 1.0f);
    __pglFlushVertices();
    setHudWriteMask(0x00ffffff);
    pglDisable(5);
    pglDisable(4);
    pglDisable(8);
    pglDisable(2);
    pglEnable(6);
    pglAlphaFunc(68, 0.0f);
    pglDisable(15);
    pglEnable(17);
    for (i = 0; i < car->spotCount; ++i) {
        float *p = projected[i];
        projectParticle(p, car->spots[i].position);
        float scale = EeMath::rsqrt(1.0f, p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
        p[0] *= scale;
        p[1] *= scale;
        p[2] *= scale;
        projected[i][3] = car->spots[i].radius * scale;
    }
    pglLoadIdentity();
    beginHudStrips();
    for (i = 0; i < car->spotCount; ++i)
        drawCarLightSpot(projected[i], car->spots[i].color, car->spots[i].intensity);
    endHudStrips();
    setHudWriteMask(0xffffffff);
    pglDisable(6);
    pglEnable(15);
    pglMatrixMode(1);
    pglPopMatrix();
    pglMatrixMode(0);
    pglPopMatrix();
    pglPopAttrib();
    __pglFlushVertices();
    pglTexFlush();
}
