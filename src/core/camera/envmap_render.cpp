#include <new>
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/surface.h"
#include "core/race/course_resource.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/system/virtual_slot.h"

extern "C" {
void pglClearColor(unsigned int color);
void pglEnable(int mode);
void pglDisable(int mode);
void pglTexFlush();
void pglOrtho(float left, float right, float bottom, float top, float nearPlane, float farPlane);
void pglPushAttrib(int mask);
void pglPopAttrib();
void setHudDrawMode(int mode);
}

struct CameraBank;

struct EnvmapScene {
    unsigned char header[20];
    ModelResource *course;
    ModelGridSearch *grid;
    unsigned char pad1c[64];
    ModelResource *sky;
    unsigned char pad60[32];
    SceneLightBlock *lighting;
};

struct EnvmapCamera {
    const VirtualSlot *vtable;
    unsigned char header[84];
    float x, y, z;

    void applyView() {
        const VirtualSlot &slot = vtable[3];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

void drawAllModelPasses(ModelResource *model);
namespace ModelSet {
void setSecondBinding(unsigned int binding);
void setSetupEnabled(int enabled);
}

static const unsigned char envmapModel[11504] __attribute__((aligned(64))) = {
#include "content/envmap_model.inc"
};

void fixupMenuModel() {
    ((ModelResource *)envmapModel)->fixup();
}

extern "C" void raceSceneViewHook(void) {
}

extern "C" void drawEnvmapScene(EnvmapScene *scene, EnvmapCamera *camera, const unsigned short *parts) {
    pglEnable(5);
    pglDisable(4);
    setHudDrawMode(3);
    pglPushMatrix();
    camera->applyView();
    pglPushMatrix();
    pglClearTranslation();
    pglRotateX(scene->lighting->skyPitch);
    gt2k_menu::setCameraParamFloat(scene->lighting->skyYaw);
    drawAllModelPasses(scene->sky);
    pglPopMatrix();
    setHudDrawMode(2);
    if (parts) {
        unsigned short count = *parts++;
        scene->course->beginDraw();
        while (count--)
            scene->course->drawParts(*parts++);
        scene->course->endDraw();
    } else {
        drawAllModelPasses(scene->course);
    }
    pglPopMatrix();
}

extern "C" void renderEnvmap(Surface *target, EnvmapScene *scene, EnvmapCamera *camera, int base) {
    pglPushAttrib(0x887);
    scene->lighting->applyClipPlane();
    target->bindDraw();
    pglClearColor(0x80000000U);
    setHudDrawMode(1);
    Surface color, depth;
    color.setFormat(0);
    color.setSize(128, 256);
    depth.setFormat(49);
    depth.setSize(128, 256);
    if (base < 0) {
        color.allocate();
        depth.allocate();
    } else {
        color.setBase(base);
        depth.setBase(base + color.getSize());
    }
    const unsigned short *parts = 0;
    if (scene->grid)
        parts = scene->grid->find(camera->x, camera->y, camera->z)->parts;
    for (int i = 0; i < 3; ++i) {
        pglMatrixMode(1);
        pglLoadIdentity();
        setCameraFrustum(-0.5f, 0.5f, -0.753778f, 0.904534f, 0.005f, 200.0f, 0.1599f);
        pglMatrixMode(0);
        pglLoadIdentity();
        pglRotateX(79.97501f);
        pglRotateZ(i * -120.0f);
        color.bindDraw();
        depth.bindDepth();
        drawEnvmapScene(scene, camera, parts);
        pglTexFlush();
        target->bindDraw();
        color.bindTexture();
        pglMatrixMode(1);
        pglLoadIdentity();
        pglOrtho(-0.9f, 0.9f, -0.9f, 0.9f, -1.0f, 1.0f);
        pglMatrixMode(0);
        pglLoadIdentity();
        pglRotateZ(240.0f - i * 120.0f);
        ModelSet::setSecondBinding(0);
        ModelSet::setSetupEnabled(0);
        drawAllModelPasses((ModelResource *)envmapModel);
        ModelSet::setSetupEnabled(1);
    }
    pglTexFlush();
    pglPopAttrib();
}

extern "C" EnvmapCamera *initEnvmapCamera(EnvmapCamera *camera);
extern "C" void destroyCameraBase(void *camera, int flags) __asm__("_$_10CameraBase");
extern "C" void captureShotEnvmap(EnvmapCamera *camera, CameraBank *bank, float fraction);

struct ShotEnvmapCamera {
    unsigned char storage[100];
    EnvmapCamera *get() { return reinterpret_cast<EnvmapCamera *>(storage); }
    ShotEnvmapCamera() { initEnvmapCamera(get()); }
    ~ShotEnvmapCamera() { destroyCameraBase(get(), 2); }
};

extern "C" void renderShotEnvmap(Surface *target, EnvmapScene *scene, CameraBank *bank, int base, float fraction) {
    ShotEnvmapCamera camera;
    captureShotEnvmap(camera.get(), bank, fraction);
    renderEnvmap(target, scene, camera.get(), base);
}
