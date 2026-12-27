#include "gt3/compiler.h"
#include "core/camera/automatic_shot.h"
#include "core/camera/automatic_camera_state.h"
#include "core/camera/zoom_projection.h"
#include "core/camera/zoom_projection_types.h"
#include "core/graphics/pgl_matrix.h"
#include "core/race/camera_setup.h"
#include "core/race/car_physics.h"
#include "core/system/pdistd_random.h"
#include "core/system/virtual_slot.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/system/rtti_runtime.h"

#ifndef EE_UINT128_TYPEDEF
#define EE_UINT128_TYPEDEF
typedef unsigned int uint128_t __attribute__((mode(TI)));
#endif

struct AutomaticCameraView {
    typedef void (*Start)(void *, void *, int, float);
    CameraMethod<Start> *methods;

    void start(void *course);
};

extern const VirtualSlot automaticCameraDispatch[];

extern "C" {
void *constructVariableCameraBase(void *camera);
void destroyVariableCameraBase(void *camera, int flags);
float cameraAtan2(float, float);
void *__tf18VariableCameraBase(void);
extern int __ti18VariableCameraBase[3];
}

inline void AutomaticShot::storeView(const float *position, const float *angle) {
    int enabled = disableInterrupts();
    pglPushMatrix();
    pglLoadIdentity();
    pglRotateZ(angle[2]);
    pglRotateX(angle[0]);
    gt2k_menu::setCameraParamFloat(angle[1]);
    translateModel(-position[0], -position[1], -position[2]);
    pglStoreMatrix(matrix);
    pglPopMatrix();
    if (enabled) EI();
}

extern "C" float automaticCameraYaw(float x, float, float z) {
    return (-cameraAtan2(x, z) + 3.1415927f) * 57.29578f;
}

AutomaticCameraState *initAutomaticCamera(AutomaticCameraState *camera) {
    constructVariableCameraBase(camera);
    camera->dispatch = reinterpret_cast<const VirtualSlot *>(automaticCameraDispatch);
    camera->seed = 0x87654321;
    camera->mode = 4;
    camera->previousMode = 4;
    return camera;
}

extern "C" void releaseAutomaticCamera(void *camera, int flags) {
    AutomaticCameraState *state = reinterpret_cast<AutomaticCameraState *>(camera);
    state->dispatch = reinterpret_cast<const VirtualSlot *>(automaticCameraDispatch);
    destroyVariableCameraBase(camera, flags);
}

void AutomaticCameraView::start(void *course) {
    methods[24].invoke((char *)this + methods[24].adjustment, course, 0, 0.0f);
}

void AutomaticShot::start(ShotState *view, RaceCourse *track, float duration) {
    unsigned *random = &seed;
    seed = (int)shotRandomSeed();
    course = track;
    scale = 1.0f;
    zoom = 1.0f / raceTangent(0.6108653f);  // 35 degrees
    elapsed = 0;
    range = 100.0f;
    if (!track) {
        int enabled = disableInterrupts();
        pglPushMatrix();
        pglLoadIdentity();
        pglStoreMatrix(matrix);
        pglPopMatrix();
        if (enabled) EI();
        return;
    }
    MapCar *car = view->targets[0]->car;
    pdistd::nextRandom(random);
    bool failed;
    if (pdistd::randFloat01(random) > 0.5f)
        failed = !placeAhead(car, track, duration);
    else
        failed = !placeBeside(car, track, duration);
    if (failed) {
        // No ground plane at the sampled location: fall back to the car itself.
        float position[4], angle[4];
        float x = car->positionX(0.0f);
        float y = car->positionY(0.0f);
        float z = car->positionZ(0.0f);
        float dx = x - car->currentX();
        float dy = y - car->currentY();
        float dz = z - car->currentZ();
        position[0] = x;
        position[1] = y + 1.0f;
        position[2] = z;
        pdistd::nextRandom(random);
        angle[0] = pdistd::randFloat01(random) * 20.0f - 10.0f;
        angle[1] = automaticCameraYaw(dx, dy, dz);
        angle[2] = 0.0f;
        storeView(position, angle);
    }
}

bool AutomaticShot::placeAhead(MapCar *car, RaceCourse *track, float duration) {
    float position[4], angle[4], plane[4];
    int hint = -1;
    int failed = 1;
    int reverse = 0;
    float x = car->positionX(0.0f);
    float y = car->positionY(0.0f);
    float z = car->positionZ(0.0f);
    float dx = x - car->currentX();
    float dy = y - car->currentY();
    float dz = z - car->currentZ();
    pdistd::nextRandom(&seed);
    if (pdistd::randFloat01(&seed) > 0.5f) reverse = 1;
    pdistd::nextRandom(&seed);
    float halfFov = (70.0f + pdistd::randFloat01(&seed) * 30.0f - 15.0f) * 0.5f;
    zoom = 1.0f / raceTangent(halfFov * 6.2831855f / 360.0f);
    pdistd::nextRandom(&seed);
    if (reverse) duration *= pdistd::randFloat01(&seed) * 0.15f + 0.05f;
    else duration *= pdistd::randFloat01(&seed) * 0.35f + 0.5f;
    pdistd::nextRandom(&seed);
    position[0] = x + dx * raceFramesPerSecond * duration + (pdistd::randFloat01(&seed) * 2.0f - 1.0f);
    position[1] = y + dy * raceFramesPerSecond * duration + 100.0f;
    pdistd::nextRandom(&seed);
    position[2] = z + dz * raceFramesPerSecond * duration + (pdistd::randFloat01(&seed) * 2.0f - 1.0f);
    track->normal(position, &hint, plane);
    if (hint >= 0 && plane[1] != 0.0f) {
        position[1] = -(position[0] * plane[0] + position[2] * plane[2] + plane[3]) / plane[1] + 0.1f;
        pdistd::nextRandom(&seed);
        position[1] += pdistd::randFloat01(&seed);
        failed = 0;
    }
    pdistd::nextRandom(&seed);
    angle[0] = -5.0f + pdistd::randFloat01(&seed) * 20.0f - 10.0f;
    pdistd::nextRandom(&seed);
    dx = x - position[0];
    dy = y - position[1];
    dz = z - position[2];
    if (reverse) {
        dx = -dx;
        dy = -dy;
        dz = -dz;
    }
    angle[1] = automaticCameraYaw(dx, dy, dz) + pdistd::randFloat01(&seed) * 20.0f - 10.0f;
    pdistd::nextRandom(&seed);
    angle[2] = pdistd::randFloat01(&seed) * 30.0f - 15.0f;
    storeView(position, angle);
    return !failed;
}

bool AutomaticShot::placeBeside(MapCar *car, RaceCourse *track, float) {
    float position[4], angle[4], plane[4];
    float ahead[4], toCar[4], toAhead[4], origin[4];
    float side = 1.0f;
    int hint = -1;
    int failed = 1;
    float x = car->positionX(0.0f);
    float y = car->positionY(0.0f);
    float z = car->positionZ(0.0f);
    float dx = x - car->currentX();
    float dy = y - car->currentY();
    float dz = z - car->currentZ();
    float length = (car->frontExtent + car->centerOffset) + (car->rearExtent - car->centerOffset);
    float width = car->width;
    pdistd::nextRandom(&seed);
    position[0] = width * 0.7f + width * pdistd::randFloat01(&seed) * 1.5f;
    position[1] = 0.0f;
    pdistd::nextRandom(&seed);
    position[2] = length * pdistd::randFloat01(&seed);
    pdistd::nextRandom(&seed);
    if (pdistd::randFloat01(&seed) < 0.5f) position[0] = -position[0];
    pdistd::nextRandom(&seed);
    if (pdistd::randFloat01(&seed) < 0.5f) position[2] = -position[2];

    int enabled = disableInterrupts();
    pglPushMatrix();
    pglLoadIdentity();
    translateModel(-position[0], -position[1], -position[2]);
    pglRotateX(-car->pitch(0.0f) * 57.29578f);
    gt2k_menu::setCameraParamFloat(-car->heading(0.0f) * 57.29578f);
    translateModel(-car->positionX(0.0f), -car->positionY(0.0f), -car->positionZ(0.0f));
    pglInvertRigidMatrix();
    origin[0] = 0.0f;
    origin[1] = 0.0f;
    origin[2] = 0.0f;
    origin[3] = 1.0f;
    projectParticle(origin, origin);
    pglPopMatrix();
    if (enabled) EI();

    position[0] = origin[0];
    position[1] = origin[1] + 100.0f;
    position[2] = origin[2];
    track->normal(position, &hint, plane);
    if (hint >= 0 && plane[1] != 0.0f) {
        position[1] = -(position[0] * plane[0] + position[2] * plane[2] + plane[3]) / plane[1] + 0.1f;
        pdistd::nextRandom(&seed);
        position[1] += pdistd::randFloat01(&seed) * 0.6f;
        failed = 0;
    }
    pdistd::nextRandom(&seed);
    float halfFov = (70.0f + pdistd::randFloat01(&seed) * 30.0f - 15.0f) * 0.5f;
    zoom = 1.0f / raceTangent(halfFov * 6.2831855f / 360.0f);
    pdistd::nextRandom(&seed);
    // Lead the car, then keep it on the appropriate edge of the field of view.
    float seconds = pdistd::randFloat01(&seed) * 2.0f + 1.0f;
    ahead[0] = x + dx * raceFramesPerSecond * seconds;
    ahead[1] = y + dy * raceFramesPerSecond * seconds;
    ahead[2] = z + dz * raceFramesPerSecond * seconds;
    toCar[0] = x - position[0];
    toCar[1] = y - position[1];
    toCar[2] = z - position[2];
    toAhead[0] = ahead[0] - position[0];
    toAhead[1] = ahead[1] - position[1];
    toAhead[2] = ahead[2] - position[2];
    angle[1] = automaticCameraYaw(toAhead[0], toAhead[1], toAhead[2]);
    if (toCar[2] * toAhead[0] - toCar[0] * toAhead[2] < 0.0f) side = -1.0f;
    pdistd::nextRandom(&seed);
    angle[0] = -5.0f + pdistd::randFloat01(&seed) * 20.0f - 10.0f;
    angle[1] += side * halfFov;
    pdistd::nextRandom(&seed);
    angle[2] = pdistd::randFloat01(&seed) * 30.0f - 15.0f;
    storeView(position, angle);
    return !failed;
}

ee_u64 claimAutomaticCameraActive(unsigned int param_0) {
    unsigned int val_1;
    ee_u64 val_2;

    val_1 = param_0 + 220;
    if (*(unsigned char **)(unsigned char *)val_1 != 0) {
        val_2 = 1;
    } else {
        *(unsigned int *)(unsigned char *)val_1 = 1;
        val_2 = 0;
    }
    return val_2;
}

int cameraReplayReturnThree(void) { return 3; }

ee_u64 automaticCameraFlags(unsigned int param_0) {
    return (short)*(unsigned short *)(unsigned char *)(param_0 + 6);
}

extern "C" void applyAutomaticFrustum(ZoomProjection *camera, const float *frustum) {
    applyZoom(camera, frustum);
}

void applyAutomaticCameraMatrix(unsigned int param_0, ee_u64 param_1, uint128_t param_2) {
    pglMultiplyMatrix((const float *)(param_0 + 64));
    return;
}

float automaticCameraWeight(void) {
    return 0.0f;
}

unsigned long cameraReplayNoValue(void) { return 0; }

ee_u64 automaticCameraInTransition(void) {
    return 1;
}

ee_u64 automaticCameraIsVisible(void) {
    return 1;
}

unsigned long cameraReplayNoLapTime(void) { return 0; }

unsigned long cameraReplayNoDistance(void) { return 0; }

unsigned long cameraReplayNoPosition(void) { return 0; }

int cameraReplayReturnNegOne(void) { return -1; }

__asm__(".comm __ti15AutomaticCamera,12,8");

extern "C" {
extern int __ti15AutomaticCamera[3];
void *__tf15AutomaticCamera(void);

void slot___tf15AutomaticCamera() __asm__("__tf15AutomaticCamera");
void slot_releaseAutomaticCamera() __asm__("releaseAutomaticCamera");
void slot_raceCameraBaseNoop() __asm__("raceCameraBaseNoop");
void slot_applyAutomaticCameraMatrix__FUiUlUI80() __asm__("applyAutomaticCameraMatrix__FUiUlUI80");
void slot_readVariableCameraPosX__FUi() __asm__("readVariableCameraPosX__FUi");
void slot_readVariableCameraPosY__FUi() __asm__("readVariableCameraPosY__FUi");
void slot_readVariableCameraPosZ__FUi() __asm__("readVariableCameraPosZ__FUi");
void slot_cameraBaseStoreProjectionMatrix() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseStoreViewMatrix() __asm__("cameraBaseStoreViewMatrix");
void slot_start__19AutomaticCameraViewPv() __asm__("start__19AutomaticCameraViewPv");
void slot_cameraReplayReturnThree__Fv() __asm__("cameraReplayReturnThree__Fv");
void slot_automaticCameraFlags__FUi() __asm__("automaticCameraFlags__FUi");
void slot_applyAutomaticFrustum() __asm__("applyAutomaticFrustum");
void slot_claimAutomaticCameraActive__FUi() __asm__("claimAutomaticCameraActive__FUi");
void slot_cameraReplayReturnNegOne__Fv() __asm__("cameraReplayReturnNegOne__Fv");
void slot_cameraReplayReturnZeroD__Fv() __asm__("cameraReplayNoPosition__Fv");
void slot_cameraReplayReturnZeroC__Fv() __asm__("cameraReplayNoDistance__Fv");
void slot_cameraReplayReturnZeroB__Fv() __asm__("cameraReplayNoLapTime__Fv");
void slot_automaticCameraIsVisible__Fv() __asm__("automaticCameraIsVisible__Fv");
void slot_automaticCameraInTransition__Fv() __asm__("automaticCameraInTransition__Fv");
void slot_raceCameraBaseStubZeroA__Fv() __asm__("raceCameraBaseStubZeroA__Fv");
void slot_cameraReplayReturnZeroA__Fv() __asm__("cameraReplayNoValue__Fv");
void slot_automaticCameraWeight__Fv() __asm__("automaticCameraWeight__Fv");
void slot_raceCameraBaseStubZeroB__Fv() __asm__("raceCameraBaseStubZeroB__Fv");
void slot_start__13AutomaticShotP9ShotStateP10RaceCoursef() __asm__("start__13AutomaticShotP9ShotStateP10RaceCoursef");
}

extern const VirtualSlot automaticCameraDispatch[] = {
    VIRTUAL_SLOT(__tf15AutomaticCamera),
    VIRTUAL_SLOT(releaseAutomaticCamera),
    VIRTUAL_SLOT(raceCameraBaseNoop),
    VIRTUAL_SLOT(applyAutomaticCameraMatrix__FUiUlUI80),
    VIRTUAL_SLOT(readVariableCameraPosX__FUi),
    VIRTUAL_SLOT(readVariableCameraPosY__FUi),
    VIRTUAL_SLOT(readVariableCameraPosZ__FUi),
    VIRTUAL_SLOT(cameraBaseStoreProjectionMatrix),
    VIRTUAL_SLOT(cameraBaseStoreViewMatrix),
    VIRTUAL_SLOT(start__19AutomaticCameraViewPv),
    VIRTUAL_SLOT(cameraReplayReturnThree__Fv),
    VIRTUAL_SLOT(automaticCameraFlags__FUi),
    VIRTUAL_SLOT(applyAutomaticFrustum),
    VIRTUAL_SLOT(claimAutomaticCameraActive__FUi),
    VIRTUAL_SLOT(cameraReplayReturnNegOne__Fv),
    VIRTUAL_SLOT(cameraReplayReturnZeroD__Fv),
    VIRTUAL_SLOT(cameraReplayReturnZeroC__Fv),
    VIRTUAL_SLOT(cameraReplayReturnZeroB__Fv),
    VIRTUAL_SLOT(automaticCameraIsVisible__Fv),
    VIRTUAL_SLOT(automaticCameraInTransition__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroA__Fv),
    VIRTUAL_SLOT(cameraReplayReturnZeroA__Fv),
    VIRTUAL_SLOT(automaticCameraWeight__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroB__Fv),
    VIRTUAL_SLOT(start__13AutomaticShotP9ShotStateP10RaceCoursef),
};

extern "C" void *__tf15AutomaticCamera(void) {
    if (!__ti15AutomaticCamera[0]) {
        __tf18VariableCameraBase();
        __rtti_si(__ti15AutomaticCamera, "15AutomaticCamera", __ti18VariableCameraBase);
    }
    return __ti15AutomaticCamera;
}
