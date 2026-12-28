#include <eetypes.h>
#include "gt3/compiler.h"
#include "core/camera/shot_bank.h"
#include "core/camera/shot_car.h"
#include "core/camera/shot_state.h"
#include "core/graphics/pgl_matrix.h"
#include "core/system/virtual_slot.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include <new>
#include "core/system/rtti_runtime.h"

struct CameraBank {
    const VirtualSlot *vtable;
    void applyView() {
        const VirtualSlot &slot = vtable[3];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct EnvmapCameraState {
    const VirtualSlot *dispatch;
    unsigned char reserved[0x50 - 4];
    float angle, scale;
    float positionX, positionY, positionZ;
};

struct EnvmapView {
    char header[16];
    float matrix[16];
    float angle, offset;
    float x, y, z;
};

extern const VirtualSlot envmapCameraDispatch[];

extern "C" {
void destroyCameraBase(void *, int) __asm__("_$_10CameraBase");
void *callCameraBaseTypeInfo(void) __asm__("__tf10CameraBase");
extern int cameraBaseTypeInfoData[2] __asm__("__ti10CameraBase");

EnvmapCameraState *initEnvmapCamera(EnvmapCameraState *camera) {
    camera->dispatch = envmapCameraDispatch;
    camera->angle = 15.0f;
    camera->scale = 0.8f;
    return camera;
}
}

void applyEnvmapCameraMatrix(unsigned int camera, ee_u64, u_long128) {
    pglMultiplyMatrix(reinterpret_cast<const EnvmapView *>(camera)->matrix);
}

extern "C" {
void buildEnvmapView(EnvmapView *view, float x, float y, float z) {
    view->x = x;
    view->y = y;
    view->z = z;
    pglPushMatrix();
    pglStoreMatrix(view->matrix);
    pglLoadIdentity();
    pglRotateX(-view->angle);
    gt2k_menu::setCameraParamFloat(180.0f);
    pglMultiplyMatrix(view->matrix);
    pglClearTranslation();
    translateModel(-view->x, -view->y, -view->z);
    translateModel(0.0f, -view->offset, 0.0f);
    pglStoreMatrix(view->matrix);
    pglPopMatrix();
}

void centerEnvmapOnCar(EnvmapView *view, MapCar *car, float fraction) {
    float x = car->positionX(fraction);
    float y = car->positionY(fraction);
    float z = car->positionZ(fraction);
    buildEnvmapView(view, x, y, z);
}

void captureEnvmapAt(EnvmapView *view, CameraBank *bank, float x, float y, float z) {
    pglPushMatrix();
    pglLoadIdentity();
    bank->applyView();
    buildEnvmapView(view, x, y, z);
    pglPopMatrix();
}

void captureShotEnvmap(EnvmapView *view, CameraBank *bank, float fraction) {
    pglPushMatrix();
    pglLoadIdentity();
    bank->applyView();
    ShotBank *shotBank = reinterpret_cast<ShotBank *>(bank);
    ShotState *shot = &shotBank->channels[shotBank->current].selection;
    centerEnvmapOnCar(view, shot->targets[0]->car, fraction);
    pglPopMatrix();
}
}

float envmapCameraPosZ(unsigned int camera) {
    return reinterpret_cast<const EnvmapCameraState *>(camera)->positionZ;
}

float envmapCameraPosY(unsigned int camera) {
    return reinterpret_cast<const EnvmapCameraState *>(camera)->positionY;
}

float envmapCameraPosX(unsigned int camera) {
    return reinterpret_cast<const EnvmapCameraState *>(camera)->positionX;
}

__asm__(".comm __ti19DynamicEnvmapCamera,12,8");

extern "C" {
extern int __ti19DynamicEnvmapCamera[3];
void *__tf19DynamicEnvmapCamera(void);
void releaseEnvmapCamera(void *camera, int flags);

void slot___tf19DynamicEnvmapCamera() __asm__("__tf19DynamicEnvmapCamera");
void slot_releaseEnvmapCamera() __asm__("releaseEnvmapCamera");
void slot_raceCameraBaseNoop() __asm__("raceCameraBaseNoop");
void slot_applyEnvmapCameraMatrix__FUiUlUI80() __asm__("applyEnvmapCameraMatrix__FUiUlUI80");
void slot_cameraBaseDefaultX__Fv() __asm__("cameraBaseDefaultX__Fv");
void slot_cameraBaseDefaultY() __asm__("cameraBaseDefaultY");
void slot_cameraBaseDefaultZ() __asm__("cameraBaseDefaultZ");
void slot_cameraBaseStoreProjectionMatrix() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseStoreViewMatrix() __asm__("cameraBaseStoreViewMatrix");
}

extern const VirtualSlot envmapCameraDispatch[] = {
    VIRTUAL_SLOT(__tf19DynamicEnvmapCamera),
    VIRTUAL_SLOT(releaseEnvmapCamera),
    VIRTUAL_SLOT(raceCameraBaseNoop),
    VIRTUAL_SLOT(applyEnvmapCameraMatrix__FUiUlUI80),
    VIRTUAL_SLOT(cameraBaseDefaultX__Fv),
    VIRTUAL_SLOT(cameraBaseDefaultY),
    VIRTUAL_SLOT(cameraBaseDefaultZ),
    VIRTUAL_SLOT(cameraBaseStoreProjectionMatrix),
    VIRTUAL_SLOT(cameraBaseStoreViewMatrix),
};

extern "C" {
void *__tf19DynamicEnvmapCamera(void) {
    if (!__ti19DynamicEnvmapCamera[0]) {
        callCameraBaseTypeInfo();
        __rtti_si(__ti19DynamicEnvmapCamera, "19DynamicEnvmapCamera", cameraBaseTypeInfoData);
    }
    return __ti19DynamicEnvmapCamera;
}

void releaseEnvmapCamera(void *camera, int flags) {
    destroyCameraBase(camera, flags);
}
}
