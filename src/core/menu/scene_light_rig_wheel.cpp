#include "core/camera/menu_car_camera.h"
#include "core/camera/showroom_camera.h"
#include "core/garage/car_model_state.h"
#include "core/graphics/menu_tire.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/surface.h"
#include "core/graphics/vram.h"
#include "core/graphics/vram_texture_buffer.h"
#include "core/menu/scene_light_rig.h"
#include "core/menu/scene_surfaces.h"
#include "core/race/show_room_car.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"

extern "C" {
void pglSetAmbient(int parameter, const float *value);
void pglLightParameter(int light, int property, const float *value);
int showroomCameraFlagAt(ShowroomFbi *arr, int bit, int idx);
}

static inline void applySingleLight(int state, int lightId, int index, int fieldBase) {
    if (showroomCameraFlagAt(showroomCameraTable(), index, state)) {
        pglEnable(lightId);
        pglLightParameter(lightId, 0, showroomCameraValues(showroomCameraTable(), fieldBase, state));
        pglLightParameter(lightId, 1, showroomCameraValues(showroomCameraTable(), fieldBase + 4, state));
        pglLightParameter(lightId, 4, showroomCameraValues(showroomCameraTable(), fieldBase + 8, state));
        pglLightParameter(lightId, 13, showroomCameraValues(showroomCameraTable(), fieldBase + 12, state));
    } else {
        pglDisable(lightId);
    }
}

extern "C" void projectModelDirection(float x, float y, float z);

struct SceneLightEntry {
    unsigned char pad00[0x8c];
    int value;
    unsigned char pad90[200 - 0x90];
};

struct SceneLightState {
    unsigned char pad00[0x28];
    int value;
};

SceneSurfaceView::SceneSurfaceView(int a, int b)
    : setup(a), camera(b), depth(0), field0c(1), field10(1) {
    setLight(0.5f, 0.5f, 0.5f);
    ambient = 0.5f;
    centerX = 320.0f;
    centerY = 112.0f;
    width = 640.0f;
    height = 224.0f;
    projectModelDirection(0.0f, 0.0f, 0.0f);
}

void setSceneLightValue(void *, SceneLightState *state, SceneLightEntry *entries, int value) {
    state->value = value;
    if (entries) {
        SceneLightEntry *end = entries + 4;
        do {
            entries->value = value;
            ++entries;
        } while (reinterpret_cast<int>(entries) < reinterpret_cast<int>(end));
    }
}

void applySceneLights(const SceneLightRig *rig, int flipY) {
    pglEnable(100);
    int state = showroomCameraIndex(rig->camera);
    pglSetAmbient(0, showroomCameraValues(showroomCameraTable(), 0, state));
    pglPushMatrix();
    if (flipY) {
        scaleModel(1.0f, -1.0f, 1.0f);
    }
    applySingleLight(state, 101, 0, 4);
    applySingleLight(state, 102, 1, 20);
    applySingleLight(state, 103, 2, 36);
    pglPopMatrix();
}

float sceneAtan2(float y, float x);

static inline float exactAbs(float value) {
    __asm__ volatile("abs.s %0, %1" : "=f"(value) : "f"(value));
    return value;
}

static inline float radiansToDegrees(float angle) {
    angle /= 3.141592f;
    angle *= 180.0f;
    return angle;
}

// Returns the wheel whose bearing from the car's origin is nearest the camera's yaw.
int SceneLightRig::facingWheel() {
    float view = camera->angles.y.position + 180.0f;
    while (view < -180.0f) view += 360.0f;
    while (view > 180.0f) view -= 360.0f;

    enum { wheelCount = 4 };
    float offset[wheelCount];
    int i;
    for (i = 0; i < wheelCount; ++i) {
        float x = car->wheelX(i, 0.0f, 0.0f);
        float z = car->wheelZ(i, 0.0f, 0.0f);
        float bearing = sceneAtan2(x, z);
        bearing = radiansToDegrees(bearing);
        offset[i] = view - bearing;
        while (offset[i] < -180.0f) offset[i] += 360.0f;
        while (offset[i] > 180.0f) offset[i] -= 360.0f;
        offset[i] = exactAbs(offset[i]);
    }

    float nearest = 360.0f;
    int wheel = -1;
    for (i = 0; i < wheelCount; ++i) {
        if (offset[i] < nearest) {
            nearest = offset[i];
            wheel = i;
        }
    }
    return wheel;
}

extern "C" void applyModelFade(CarModelState *state);
extern "C" void resetModelFade(CarModelState *);
extern "C" void pglPreMultiplyMatrix(const float *) __asm__("applyReflectionMatrix");
namespace gt2k_menu {
void prepareCarPreviewA(void *data);
}

struct PreviewCameraOps {
    const VirtualSlot *vtable;
    void project() {
        const VirtualSlot &slot = vtable[2];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    void loadView() {
        const VirtualSlot &slot = vtable[3];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

void SceneLightRig::drawModel(CarModelState *model, MenuTireState *tires, int reflected, int drawTire) {
    pglEnable(15);
    pglSetReadMode(0);
    pglPushMatrix();
    applyModelFade(model);
    applySceneLights(this, reflected);
    reinterpret_cast<PreviewCameraOps *>(camera)->loadView();
    if (reflected) {
        float matrix[16];
        pglEnable(20);
        pglStoreMatrix(matrix);
        scaleModel(1.0f, -1.0f, 1.0f);
        pglPushMatrix();
        pglInvertRigidMatrix();
        pglPreMultiplyMatrix(matrix);
        pglStoreMatrix(matrix);
        pglSetTextureTransform(matrix);
        pglPopMatrix();
        pglSetReadMode(1);
    } else {
        gt2k_menu::prepareCarPreviewA(model);
    }
    float radius = car->frontTireRadius();
    translateModel(0.0f, radius - car->rideHeight(0, 0.0f, 0.0f), 0.0f);
    model->draw();
    if (tires) {
        // This build leaves the optional wheel exclusion disabled.
        int hiddenWheel = -1;
        for (int i = 0; i < 4; ++i) {
            if (!reflected && hiddenWheel == i)
                continue;
            pglPushMatrix();
            float x = car->wheelX(i, 0.0f, 0.0f);
            float y = car->rideHeight(i, 0.0f, 0.0f);
            float z = car->wheelZ(i, 0.0f, 0.0f);
            translateModel(x, y, z);
            float toe = car->wheelToe(i, 0.0f, 0.0f) * 57.29578f;
            float camber = car->wheelCamber(i, 0.0f, 0.0f) * 57.29578f;
            tires[i].drawWheel(toe, camber, 0.0f, drawTire, 1);
            pglPopMatrix();
        }
    }
    resetModelFade(model);
    pglPopMatrix();
    pglSetReadMode(0);
    pglDisable(20);
}

namespace gt2k_menu {

extern Surface *g_loggerSurface;

struct LoggerSurfacePair {
    unsigned char pad00[20];
    Surface primary;
    Surface secondary;

    void allocateSurfaces();
};

void LoggerSurfacePair::allocateSurfaces() {
    Surface *src = g_loggerSurface;
    secondary = *src;
    secondary.setFormat(0);
    secondary.allocate();
    primary = *src;
    primary.setFormat(0);
    primary.allocate();
}

} // namespace gt2k_menu

void releaseSceneSurfaces(unsigned int address) {
    SceneSurfaceView *view = reinterpret_cast<SceneSurfaceView *>(address);
    view->surfaceB.release();
    view->surfaceA.release();
}

extern "C" void setHudBlend(int func);
// The preview and environment map pass packed RGBA as unsigned, unlike the signed PGL declaration.
extern "C" void clearPreviewColor(unsigned int) __asm__("pglClearColor");
namespace ModelSet {
void setSecondBinding(unsigned int binding);
}

struct PreviewView : SceneLightRig {
    TexTable *textures;
    int field0c, field10;
    Surface draw, read;
    float lightX, lightY, lightZ, ambient;
    float centerX, centerY, width, height;
};

struct SampleOffset { float x, y; };

// Subpixel positions of each sample when the preview is drawn 1 to 5 times.
static SampleOffset oneSample[] = { { 0.0f, 0.0f } };
static SampleOffset twoSamples[] = { { 0.25f, 0.75f }, { 0.75f, 0.25f } };
static SampleOffset threeSamples[] = {
    { 0.5033923f, 0.8317967f }, { 0.78060764f, 0.2504381f }, { 0.2261829f, 0.41315535f },
};
static SampleOffset fourSamples[] = {
    { 0.375f, 0.25f }, { 0.125f, 0.75f }, { 0.875f, 0.25f }, { 0.625f, 0.75f },
};
static SampleOffset fiveSamples[] = {
    { 0.5f, 0.5f }, { 0.3f, 0.1f }, { 0.7f, 0.9f }, { 0.9f, 0.3f }, { 0.1f, 0.7f },
};
const SampleOffset *previewSampleOffsets[6] = {
    0, oneSample, twoSamples, threeSamples, fourSamples, fiveSamples,
};

extern "C" void drawCarPreviewPass(PreviewView *view, CarModelState *model, MenuTireState *tires,
                                   int color, int previousColor, float fade, float colorFade,
                                   int reflected, int flags, int drawTire, int samples) {
#if !GT3_SHOWROOM_AMBIENT_LIGHTING
    Surface &target = *gt2k_menu::g_loggerSurface;
#else
    Surface target = *gt2k_menu::g_loggerSurface;
    target.setFieldMode(0);
#endif
    pglPushAttrib(0x887);
    model->resetFlag(flags);
    SceneLightState *body = reinterpret_cast<SceneLightState *>(model);
    SceneLightEntry *wheels = reinterpret_cast<SceneLightEntry *>(tires);
    setSceneLightValue(view, body, wheels, color);
    Surface &read = view->read;
    read.bindRead();
    view->draw.bindDraw();
    gGraphicsMemory.fieldDepth.bindDepth();
    VramTextureBuffer buffer;
    buffer.upload(view->textures);
    ModelSet::setSecondBinding(reinterpret_cast<unsigned int>(view->textures->entries));

    pglMatrixMode(1);
    GraphicsMemory &display = gGraphicsMemory;
    pglPushMatrix();
    pglLoadIdentity();
    reinterpret_cast<PreviewCameraOps *>(view->camera)->project();
    pglAspectRatio(VIDEO_ASPECT_RATIO);
    if (display.field)
        scaleModel(0.75f, 1.0f, 1.0f);
    scaleModel(1.0f, view->width * 0.35f / view->height, 1.0f);
    pglMatrixMode(0);
    pglPushMatrix();
    pglLoadIdentity();
    pglDisable(8);
    pglEnable(5);
    setHudBlend(3);
    pglBlendFunc(1, 1, 1, 1);

    // Split the jittered samples between the two paint variants during a color change.
    int split = (int)((1.0f - colorFade) * (samples - 1)) + 1;
    float fraction = (float)split / samples;
    for (int i = 0; i < samples; ++i) {
        if (i == split)
            setSceneLightValue(view, body, wheels, previousColor);
        pglDepthMask(1);
        clearPreviewColor(0x80000000U);
        setHudDrawMode(3);
        if (!reflected) {
            setHudWriteMask(0x00ffffff);
            view->draw.copyFrom(&target, 0, 0);
            setHudWriteMask(0xffffffff);
        }
        setGraphOffset(previewSampleOffsets[samples][i].x * 0.6f, previewSampleOffsets[samples][i].y * 0.6f);
        view->drawModel(model, tires, reflected, drawTire);
        float weight = 1.0f / (i + 1);
        if (samples == 2 && i >= split)
            weight *= colorFade / fraction;
        pglBlendBuffers(5, weight);
    }
    target.bindDraw();
    read.bindTexture();
    pglTexParameter(3, 0);
    pglTexParameter(2, 0);
    pglDisable(5);
    pglDisable(4);
    pglEnable(6);
    if (reflected)
        pglAlphaFunc(104, fade * 0.65f);
    else
        pglAlphaFunc(100, fade);
    pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    float width = target.width;
    float height = target.getDisplayHeight();
    pglTexRect(0.0f, 0.0f, width, height, 0.0f, 0.0f, read.width, read.height);
    pglMatrixMode(1);
    pglPopMatrix();
    pglMatrixMode(0);
    pglPopMatrix();
    pglDisable(5);
    pglDisable(100);
    pglDisable(15);
    pglDisable(9);
    pglDisable(4);
    pglDisable(3);
    pglDisable(6);
    pglPopAttrib();
}
