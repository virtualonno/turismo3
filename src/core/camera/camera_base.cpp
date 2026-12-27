#include "core/graphics/pgl_matrix.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"

extern const VirtualSlot cameraBaseDispatch[];

extern "C" {
void slot___tf10CameraBase() __asm__("__tf10CameraBase");
void slot_destroyCameraBase() __asm__("_$_10CameraBase");
void slot_raceCameraBaseNoop() __asm__("raceCameraBaseNoop");
void slot_cameraEmptyHookTwo() __asm__("cameraEmptyHookTwo");
void slot_cameraBaseDefaultX__Fv() __asm__("cameraBaseDefaultX__Fv");
void slot_cameraBaseDefaultY() __asm__("cameraBaseDefaultY");
void slot_cameraBaseDefaultZ() __asm__("cameraBaseDefaultZ");
void slot_cameraBaseStoreProjectionMatrix() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseStoreViewMatrix() __asm__("cameraBaseStoreViewMatrix");
}

extern "C" void destroyCameraBase(void *, int) __asm__("_$_10CameraBase");

extern "C" void destroyCameraBase(void *object, int flags) {
    *(const VirtualSlot **)object = cameraBaseDispatch;
    if (flags & 1) {
        operator delete(object);
    }
}

extern "C" void raceCameraBaseNoop(void) {
}

extern "C" void cameraEmptyHookTwo(void) {
}

float cameraBaseDefaultX(void) {
    return 0.0f;
}

extern "C" float cameraBaseDefaultY(void) {
    return 0.0f;
}

extern "C" float cameraBaseDefaultZ(void) {
    return 0.0f;
}

extern "C" void cameraBaseStoreProjectionMatrix(void *camera, void *matrix) {
    pglPushMatrix();
    pglLoadIdentity();
    const VirtualSlot *vtable = *(const VirtualSlot **)camera;
    reinterpret_cast<void (*)(void *)>(vtable[2].function)(
        reinterpret_cast<char *>(camera) + vtable[2].adjust);
    pglStoreMatrix((float *)matrix);
    pglPopMatrix();
}

extern "C" void cameraBaseStoreViewMatrix(void *camera, void *matrix) {
    pglPushMatrix();
    pglLoadIdentity();
    const VirtualSlot *vtable = *(const VirtualSlot **)camera;
    reinterpret_cast<void (*)(void *)>(vtable[3].function)(
        reinterpret_cast<char *>(camera) + vtable[3].adjust);
    pglStoreMatrix((float *)matrix);
    pglPopMatrix();
}

extern const VirtualSlot cameraBaseDispatch[] = {
    VIRTUAL_SLOT(__tf10CameraBase),
    VIRTUAL_SLOT(destroyCameraBase),
    VIRTUAL_SLOT(raceCameraBaseNoop),
    VIRTUAL_SLOT(cameraEmptyHookTwo),
    VIRTUAL_SLOT(cameraBaseDefaultX__Fv),
    VIRTUAL_SLOT(cameraBaseDefaultY),
    VIRTUAL_SLOT(cameraBaseDefaultZ),
    VIRTUAL_SLOT(cameraBaseStoreProjectionMatrix),
    VIRTUAL_SLOT(cameraBaseStoreViewMatrix),
};

__asm__(".comm __ti10CameraBase,8,8");

extern "C" {
extern int __ti10CameraBase[2];

void *__tf10CameraBase(void) {
    if (!__ti10CameraBase[0]) {
        __rtti_user(__ti10CameraBase, "10CameraBase");
    }
    return __ti10CameraBase;
}
}
