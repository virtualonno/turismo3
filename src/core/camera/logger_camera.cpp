#include "gt3/compiler.h"
#include "core/camera/automatic_shot.h"
#include "core/camera/variable_camera_base.h"
#include "core/camera/zoom_projection.h"
#include "core/camera/zoom_projection_types.h"
#include "core/graphics/pgl_matrix.h"
#include "core/system/virtual_slot.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/system/rtti_runtime.h"

extern "C" void *constructVariableCameraBase(void *camera);

extern "C" void *constructLoggerCamera(void *camera) {
    extern const VirtualSlot loggerCameraDispatch[];
    struct Cam {
        const VirtualSlot *vtable;
        signed char f04;
        signed char f05;
    };
    Cam *c = (Cam *)camera;
    constructVariableCameraBase(c);
    c->vtable = loggerCameraDispatch;
    c->f04 = 0;
    c->f05 = 0;
    return c;
}

extern "C" void destroyVariableCameraBase(void *camera, int flags);

extern "C" void destroyLoggerCamera(void *camera, int flags) {
    extern const VirtualSlot loggerCameraDispatch[];
    VariableCameraBaseState *c = reinterpret_cast<VariableCameraBaseState *>(camera);
    c->dispatch = loggerCameraDispatch;
    destroyVariableCameraBase(camera, flags);
}

struct FollowCamera {
    unsigned char pad00[64];
    float matrix[16];
    float aspect, pad84, zoom;
    unsigned char pad8c[68];
    float range;
    int padd4, updated;
    int frame, pade0, held;
    unsigned char pade8[24];
    float height, distance, blend, pitch;

    void setup();
    int update(ShotRace *, struct CameraInput *, ShotState *);
};

void FollowCamera::setup() {
    aspect = 1.0f;
    float tangent = raceTangent(0.69813174f);
    range = 100.0f;
    zoom = 1.0f / tangent;
    frame = 0;
    held = 0;
    height = 5.0f;
    distance = 10.0f;
    blend = 70.0f;
    pitch = 20.0f;
}

struct CameraInput {
    char prefix[192];
    const VirtualSlot *vtable;
    int poll() {
        const VirtualSlot &slot = vtable[6];
        return reinterpret_cast<int (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

int FollowCamera::update(ShotRace *, CameraInput *input, ShotState *shot) {
    if (input) input->poll();
    if (*(unsigned short *)&shot->changed) updated = 0;
    MapCar *car = shot->targets[0]->car;
    int enabled = disableInterrupts();
    pglPushMatrix();
    pglLoadIdentity();
    pglRotateX(pitch);
    translateModel(0.0f, -height, -distance);
    gt2k_menu::setCameraParamFloat(-car->heading(0.0f) * 57.29578f);
    float x = -car->positionX(0.0f);
    float y = -car->positionY(0.0f);
    float z = -car->positionZ(0.0f);
    translateModel(x, y, z);
    pglStoreMatrix(matrix);
    pglPopMatrix();
    if (enabled) EI();
    return 1;
}

ee_u64 loggerCameraMode(void) {
    return 2;
}

ee_u64 loggerCameraFlags(unsigned int param_0) {
    return (short)*(unsigned short *)(unsigned char *)(param_0 + 6);
}

#ifndef EE_UINT128_TYPEDEF
#define EE_UINT128_TYPEDEF
typedef unsigned int uint128_t __attribute__((mode(TI)));
#endif

extern "C" void applyLoggerCameraFrustum(void *camera, float *frustum) {
    VariableCameraBaseState *state = reinterpret_cast<VariableCameraBaseState *>(camera);
    float zoom = state->zoom[0];
    setCameraFrustum(frustum[0], frustum[1], frustum[3], frustum[2], frustum[4], frustum[5], frustum[6] * zoom);
    applyCameraMipmapLod(reinterpret_cast<ZoomProjection *>(camera), state->zoom[0]);
}

void applyLoggerCameraMatrix(unsigned int param_0, ee_u64 param_1, uint128_t param_2) {
    pglMultiplyMatrix((const float *)(param_0 + 64));
    return;
}

float loggerCameraWeight(void) {
    return 0.0f;
}

unsigned long cameraStubReturnZeroFour ( void ) { return 0 ; }

ee_u64 loggerCameraInTransition(void) {
    return 1;
}

ee_u64 loggerCameraIsVisible(void) {
    return 1;
}

ee_u64 loggerCameraIsOutside(void) {
    return 0;
}

ee_u64 loggerCameraChangeReason(void) {
    return 0;
}

ee_u64 loggerCameraIsActive(void) {
    return 1;
}

int cameraStubReturnNegOneTwo ( void ) { return - 1 ; }

__asm__(".comm __ti12LoggerCamera,12,8");

extern "C" {
void *__tf18VariableCameraBase(void);
extern int __ti18VariableCameraBase[3];
extern int __ti12LoggerCamera[3];
void *__tf12LoggerCamera(void);

void slot___tf12LoggerCamera() __asm__("__tf12LoggerCamera");
void slot_destroyLoggerCamera() __asm__("destroyLoggerCamera");
void slot_raceCameraBaseNoop() __asm__("raceCameraBaseNoop");
void slot_applyLoggerCameraMatrix__FUiUlUI80() __asm__("applyLoggerCameraMatrix__FUiUlUI80");
void slot_readVariableCameraPosX__FUi() __asm__("readVariableCameraPosX__FUi");
void slot_readVariableCameraPosY__FUi() __asm__("readVariableCameraPosY__FUi");
void slot_readVariableCameraPosZ__FUi() __asm__("readVariableCameraPosZ__FUi");
void slot_cameraBaseStoreProjectionMatrix() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseStoreViewMatrix() __asm__("cameraBaseStoreViewMatrix");
void slot_setup__12FollowCamera() __asm__("setup__12FollowCamera");
void slot_loggerCameraMode__Fv() __asm__("loggerCameraMode__Fv");
void slot_loggerCameraFlags__FUi() __asm__("loggerCameraFlags__FUi");
void slot_applyLoggerCameraFrustum() __asm__("applyLoggerCameraFrustum");
void slot_update__12FollowCameraP8ShotRaceP11CameraInputP9ShotState() __asm__("update__12FollowCameraP8ShotRaceP11CameraInputP9ShotState");
void slot_cameraStubReturnNegOneTwo__Fv() __asm__("cameraStubReturnNegOneTwo__Fv");
void slot_loggerCameraIsActive__Fv() __asm__("loggerCameraIsActive__Fv");
void slot_loggerCameraChangeReason__Fv() __asm__("loggerCameraChangeReason__Fv");
void slot_loggerCameraIsOutside__Fv() __asm__("loggerCameraIsOutside__Fv");
void slot_loggerCameraIsVisible__Fv() __asm__("loggerCameraIsVisible__Fv");
void slot_loggerCameraInTransition__Fv() __asm__("loggerCameraInTransition__Fv");
void slot_raceCameraBaseStubZeroA__Fv() __asm__("raceCameraBaseStubZeroA__Fv");
void slot_cameraStubReturnZeroFour__Fv() __asm__("cameraStubReturnZeroFour__Fv");
void slot_loggerCameraWeight__Fv() __asm__("loggerCameraWeight__Fv");
void slot_raceCameraBaseStubZeroB__Fv() __asm__("raceCameraBaseStubZeroB__Fv");
}

extern const VirtualSlot loggerCameraDispatch[] = {
    VIRTUAL_SLOT(__tf12LoggerCamera),
    VIRTUAL_SLOT(destroyLoggerCamera),
    VIRTUAL_SLOT(raceCameraBaseNoop),
    VIRTUAL_SLOT(applyLoggerCameraMatrix__FUiUlUI80),
    VIRTUAL_SLOT(readVariableCameraPosX__FUi),
    VIRTUAL_SLOT(readVariableCameraPosY__FUi),
    VIRTUAL_SLOT(readVariableCameraPosZ__FUi),
    VIRTUAL_SLOT(cameraBaseStoreProjectionMatrix),
    VIRTUAL_SLOT(cameraBaseStoreViewMatrix),
    VIRTUAL_SLOT(setup__12FollowCamera),
    VIRTUAL_SLOT(loggerCameraMode__Fv),
    VIRTUAL_SLOT(loggerCameraFlags__FUi),
    VIRTUAL_SLOT(applyLoggerCameraFrustum),
    VIRTUAL_SLOT(update__12FollowCameraP8ShotRaceP11CameraInputP9ShotState),
    VIRTUAL_SLOT(cameraStubReturnNegOneTwo__Fv),
    VIRTUAL_SLOT(loggerCameraIsActive__Fv),
    VIRTUAL_SLOT(loggerCameraChangeReason__Fv),
    VIRTUAL_SLOT(loggerCameraIsOutside__Fv),
    VIRTUAL_SLOT(loggerCameraIsVisible__Fv),
    VIRTUAL_SLOT(loggerCameraInTransition__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroA__Fv),
    VIRTUAL_SLOT(cameraStubReturnZeroFour__Fv),
    VIRTUAL_SLOT(loggerCameraWeight__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroB__Fv),
};

extern "C" void *__tf12LoggerCamera(void) {
    if (!__ti12LoggerCamera[0]) {
        __tf18VariableCameraBase();
        __rtti_si(__ti12LoggerCamera, "12LoggerCamera", __ti18VariableCameraBase);
    }
    return __ti12LoggerCamera;
}
