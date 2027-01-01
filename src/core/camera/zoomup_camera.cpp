#include "core/camera/camera_motion.h"
#include "core/camera/rotation_damper.h"
#include "core/camera/shot_car.h"
#include "core/camera/shot_state.h"
#include "core/camera/shot_transition.h"
#include "core/camera/zoom_projection.h"
#include "core/camera/zoom_projection_types.h"
#include "core/system/virtual_slot.h"
#include "core/graphics/pgl_matrix.h"
#include "core/menu/interrupt_lock.h"
#include "core/race/car_physics.h"
#include "core/race/race_course.h"
#include "core/system/pdistd_random.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/system/rtti_runtime.h"

#define degrees(radians) ((radians) * 57.29578f)
#define metresPerSecond(kmh) ((kmh) * 1000.0f / 3600.0f)

struct ZoomupCameraState;

struct ZoomupTarget {
    char pad00[24];
    unsigned targetAddress;
};

struct ZoomupShot : ZoomProjection {
    char pad8c[68];
    float range;
    char padd4[8];
    int elapsed, pade0;
    float roll;
    char pade8[24];
    unsigned seed;
    char pad104[8];
    float fov, distance, height, lateral;
    char pad11c[8];
    float rate;
    int rear;
    unsigned position[3], rotation[3];
    CameraSpring pan, tilt;
    float shakiness;

    // The two triples that start clears are the running state of the vibration.
    CameraShake &pitchShake() { return *reinterpret_cast<CameraShake *>(position); }
    CameraShake &yawShake() { return *reinterpret_cast<CameraShake *>(rotation); }

    void start(ZoomupTarget *);
    int update(ShotRace *race, void *input, ShotState *shot);
};

extern "C" void destroyVariableCameraBase(void *camera, int flags);

extern "C" void *constructVariableCameraBase(void *camera);

extern "C" void *constructZoomupCamera(void *camera) {
    extern const VirtualSlot zoomupCameraDispatch[];
    struct Cam {
        const VirtualSlot *vtable;
        signed char f04;
        signed char f05;
        char pad06[250];
        unsigned int seed;
    };
    Cam *c = (Cam *)camera;
    constructVariableCameraBase(c);
    c->vtable = zoomupCameraDispatch;
    c->seed = 0x87654321;
    c->f04 = 5;
    c->f05 = 5;
    return c;
}

extern "C" void destroyZoomupCamera(void *camera, int flags) {
    extern const VirtualSlot zoomupCameraDispatch[];
    *(reinterpret_cast<const VirtualSlot **>(camera)) = zoomupCameraDispatch;
    destroyVariableCameraBase(camera, flags);
}

extern "C" void cameraEmptyHookOne(void) {
}

void ZoomupShot::start(ZoomupTarget *view) {
    unsigned *random = &seed;
    seed = (int)shotRandomSeed();
    MapCar *car = ((CameraTarget *)view->targetAddress)->car;
    float front = car->frontExtent + car->centerOffset;
    float back = car->rearExtent - car->centerOffset;
    scale = 1.0f;
    zoom = 1.0f / raceTangent(0.21816616f);
    elapsed = 0;
    float extent = front;
    pdistd::nextRandom(random);
    roll = pdistd::randFloat01(random) * 40.0f - 20.0f;
    pdistd::nextRandom(random);
    rear = pdistd::randFloat01(random) < 0.5f;
    if (rear) extent = back;
    pdistd::nextRandom(random);
    distance = extent + 2.5f + pdistd::randFloat01(random) * 4.0f;
    pdistd::nextRandom(random);
    height = -(pdistd::randFloat01(random) * 1.2f + 0.1f);
    pdistd::nextRandom(random);
    lateral = pdistd::randFloat01(random) * 3.0f - 1.5f;
    pdistd::nextRandom(random);
    if (pdistd::randFloat01(random) < 0.3f) {
        lateral = 0.0f;
        roll = 0.0f;
    }
    pdistd::nextRandom(random);
    rate = -(pdistd::randFloat01(random) * 0.5f + 0.2f);
    float focus = distance;
    pdistd::nextRandom(random);
    if (pdistd::randFloat01(random) < 0.5f) focus -= extent;
    range = focus;
    pdistd::nextRandom(random);
    fov = pdistd::randFloat01(random) * 15.0f + 25.0f;
    zoom = 1.0f / raceTangent(fov * 0.5f * 6.2831855f / 360.0f);
    resetTriple(position);
    resetTriple(rotation);
    pan.reset(0.0f, 0.0f);
    tilt.reset(0.0f, 0.0f);
}

/* Rides ahead of or behind the car, shaking harder with speed, and is lifted once if it dips into the ground. */
int ZoomupShot::update(ShotRace *race, void *, ShotState *shot) {
    float speedSquared = 0.0f;
    MapCar *car = shot->targets[0]->car;
    float vx, vy, vz;
    if (reinterpret_cast<ShotTransition *>(shot)->savedPosition(&vx, &vy, &vz)) {
        float x, y, z;
        shotTargetPosition(shot, 0, &x, &y, &z);
        vx = (x - vx) * raceFramesPerSecond;
        vy = (y - vy) * raceFramesPerSecond;
        vz = (z - vz) * raceFramesPerSecond;
        speedSquared = vx * vx + vy * vy + vz * vz;
    }

    const float limit = metresPerSecond(40.0f) * metresPerSecond(40.0f);
    float excess = speedSquared - metresPerSecond(5.0f) * metresPerSecond(5.0f);
    if (excess < 0.0f) excess = 0.0f;
    if (excess > limit) excess = limit;
    float strength = excess * 57.5f / limit;
    pitchShake().advance(&seed, strength);
    yawShake().advance(&seed, strength);
    pdistd::nextRandom(&seed);
    if (pdistd::randFloat01(&seed) < 0.5f) {
        pdistd::nextRandom(&seed);
        pan.advance((pdistd::randFloat01(&seed) - 0.5f) * 750.0f);
        pdistd::nextRandom(&seed);
        tilt.advance((pdistd::randFloat01(&seed) - 0.5f) * 750.0f);
    } else {
        pan.advance(0.0f);
        tilt.advance(0.0f);
    }
    shakiness = excess / limit;

    int lifted = 0;
    int enabled = disableInterrupts();
    pglPushMatrix();
    float x = lateral;
    float y = height;
    float z = distance;
    if (rear) z = -z;
place:
    float pitch = courseCameraPitch(x, y - rate, z);
    float yaw = courseCameraYaw(x, y - rate, z);
    pglLoadIdentity();
    pglRotateX(pitchShake().level());
    pglRotateX(tilt.level() * shakiness);
    gt2k_menu::setCameraParamFloat(yawShake().level() * 0.8f);
    gt2k_menu::setCameraParamFloat(pan.level() * 0.25f * shakiness);
    pglRotateZ(roll);
    pglRotateX(pitch);
    gt2k_menu::setCameraParamFloat(yaw);
    translateModel(x, y, z);
    gt2k_menu::setCameraParamFloat(degrees(-car->heading(0.0f)));
    float carX = -car->positionX(0.0f);
    float carY = -car->positionY(0.0f);
    float carZ = -car->positionZ(0.0f);
    translateModel(carX, carY, carZ);
    pglStoreMatrix(matrix);
    if (!lifted) {
        float origin[4], plane[4], position[4];
        int hint = -1;
        int raised = 0;
        lifted = 1;
        pglInvertRigidMatrix();
        origin[0] = 0.0f;
        origin[1] = 0.0f;
        origin[2] = 0.0f;
        origin[3] = 1.0f;
        projectParticle(origin, origin);
        position[0] = origin[0];
        position[1] = origin[1];
        position[2] = origin[2];
        race->course->normal(position, &hint, plane);
        if (hint >= 0 && plane[1] != 0.0f) {
            position[1] = -(position[0] * plane[0] + position[2] * plane[2] + plane[3]) / plane[1] + 0.2f;
            if (origin[1] < position[1]) {
                raised = 1;
                y -= position[1] - origin[1];
            }
        }
        if (raised) goto place;
    }
    pglPopMatrix();
    if (enabled) EI();
    return 1;
}

int cameraStubReturnThreeThree ( void ) { return 3 ; }

int cameraStubReturnBufSize ( void ) { return 16384 ; }

unsigned long zoomupCameraChangeReason(void) {
    return 0;
}

unsigned zoomupTargetIndex(ZoomupCameraState *, void *, const CameraTarget *target) {
    return reinterpret_cast<const ShotState *>(target)->changed;
}

extern "C" void applyZoomupFrustum(ZoomProjection *camera, const float *frustum) {
    applyZoom(camera, frustum);
}

#ifndef EE_UINT128_TYPEDEF
#define EE_UINT128_TYPEDEF
typedef unsigned int uint128_t __attribute__((mode(TI)));
#endif

void applyZoomupCameraMatrix(unsigned int param_0, unsigned long param_1, uint128_t param_2) {
    pglMultiplyMatrix((const float *)(param_0 + 64));
    return;
}

float zoomupCameraWeight(void) {
    return 1.0f;
}

unsigned long zoomupCameraCanCut(void) {
    return 0;
}

unsigned long zoomupCameraInTransition(void) {
    return 1;
}

unsigned long zoomupCameraIsVisible(void) {
    return 1;
}

unsigned long zoomupCameraIsActive(void) {
    return 1;
}

int cameraStubReturnNegOneThree ( void ) { return - 1 ; }

__asm__(".comm __ti12ZoomupCamera,12,8");

extern "C" {
void *__tf18VariableCameraBase(void);
extern int __ti18VariableCameraBase[3];
extern int __ti12ZoomupCamera[3];
void *__tf12ZoomupCamera(void);

void slot___tf12ZoomupCamera() __asm__("__tf12ZoomupCamera");
void slot_destroyZoomupCamera() __asm__("destroyZoomupCamera");
void slot_raceCameraBaseNoop() __asm__("raceCameraBaseNoop");
void slot_applyZoomupCameraMatrix__FUiUlUI80() __asm__("applyZoomupCameraMatrix__FUiUlUI80");
void slot_readVariableCameraPosX__FUi() __asm__("readVariableCameraPosX__FUi");
void slot_readVariableCameraPosY__FUi() __asm__("readVariableCameraPosY__FUi");
void slot_readVariableCameraPosZ__FUi() __asm__("readVariableCameraPosZ__FUi");
void slot_cameraBaseStoreProjectionMatrix() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseStoreViewMatrix() __asm__("cameraBaseStoreViewMatrix");
void slot_cameraEmptyHookOne() __asm__("cameraEmptyHookOne");
void slot_cameraStubReturnThreeThree__Fv() __asm__("cameraStubReturnThreeThree__Fv");
void slot_cameraStubReturnBufSize__Fv() __asm__("cameraStubReturnBufSize__Fv");
void slot_applyZoomupFrustum() __asm__("applyZoomupFrustum");
void slot_update__10ZoomupShotP8ShotRacePvP9ShotState() __asm__("update__10ZoomupShotP8ShotRacePvP9ShotState");
void slot_cameraStubReturnNegOneThree__Fv() __asm__("cameraStubReturnNegOneThree__Fv");
void slot_zoomupCameraIsActive__Fv() __asm__("zoomupCameraIsActive__Fv");
void slot_zoomupCameraChangeReason__Fv() __asm__("zoomupCameraChangeReason__Fv");
void slot_zoomupTargetIndex__FP17ZoomupCameraStatePvPC12CameraTarget() __asm__("zoomupTargetIndex__FP17ZoomupCameraStatePvPC12CameraTarget");
void slot_zoomupCameraIsVisible__Fv() __asm__("zoomupCameraIsVisible__Fv");
void slot_zoomupCameraInTransition__Fv() __asm__("zoomupCameraInTransition__Fv");
void slot_raceCameraBaseStubZeroA__Fv() __asm__("raceCameraBaseStubZeroA__Fv");
void slot_zoomupCameraCanCut__Fv() __asm__("zoomupCameraCanCut__Fv");
void slot_zoomupCameraWeight__Fv() __asm__("zoomupCameraWeight__Fv");
void slot_raceCameraBaseStubZeroB__Fv() __asm__("raceCameraBaseStubZeroB__Fv");
void slot_start__10ZoomupShotP12ZoomupTarget() __asm__("start__10ZoomupShotP12ZoomupTarget");
}

extern const VirtualSlot zoomupCameraDispatch[] = {
    VIRTUAL_SLOT(__tf12ZoomupCamera),
    VIRTUAL_SLOT(destroyZoomupCamera),
    VIRTUAL_SLOT(raceCameraBaseNoop),
    VIRTUAL_SLOT(applyZoomupCameraMatrix__FUiUlUI80),
    VIRTUAL_SLOT(readVariableCameraPosX__FUi),
    VIRTUAL_SLOT(readVariableCameraPosY__FUi),
    VIRTUAL_SLOT(readVariableCameraPosZ__FUi),
    VIRTUAL_SLOT(cameraBaseStoreProjectionMatrix),
    VIRTUAL_SLOT(cameraBaseStoreViewMatrix),
    VIRTUAL_SLOT(cameraEmptyHookOne),
    VIRTUAL_SLOT(cameraStubReturnThreeThree__Fv),
    VIRTUAL_SLOT(cameraStubReturnBufSize__Fv),
    VIRTUAL_SLOT(applyZoomupFrustum),
    VIRTUAL_SLOT(update__10ZoomupShotP8ShotRacePvP9ShotState),
    VIRTUAL_SLOT(cameraStubReturnNegOneThree__Fv),
    VIRTUAL_SLOT(zoomupCameraIsActive__Fv),
    VIRTUAL_SLOT(zoomupCameraChangeReason__Fv),
    VIRTUAL_SLOT(zoomupTargetIndex__FP17ZoomupCameraStatePvPC12CameraTarget),
    VIRTUAL_SLOT(zoomupCameraIsVisible__Fv),
    VIRTUAL_SLOT(zoomupCameraInTransition__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroA__Fv),
    VIRTUAL_SLOT(zoomupCameraCanCut__Fv),
    VIRTUAL_SLOT(zoomupCameraWeight__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroB__Fv),
    VIRTUAL_SLOT(start__10ZoomupShotP12ZoomupTarget),
};

extern "C" void *__tf12ZoomupCamera(void) {
    if (!__ti12ZoomupCamera[0]) {
        __tf18VariableCameraBase();
        __rtti_si(__ti12ZoomupCamera, "12ZoomupCamera", __ti18VariableCameraBase);
    }
    return __ti12ZoomupCamera;
}
