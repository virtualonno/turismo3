#include "gt3/compiler.h"
#include "core/camera/automatic_shot.h"
#include "core/camera/matrix_shot.h"
#include "core/camera/rotation_damper.h"
#include "core/camera/shot_state.h"
#include "core/camera/zoom_projection.h"
#include "core/camera/zoom_projection_types.h"
#include "core/graphics/ee_math.h"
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

struct MatrixCameraState {
    const VirtualSlot *dispatch;
    signed char mode, previousMode;
    unsigned char pad06[250];
    unsigned seed;
};

struct MatrixCameraView {
    typedef void (*Start)(void *, void *, float);
    CameraMethod<Start> *methods;

    void start(void *course);
};

struct MatrixShotTriggerState {
    unsigned char reserved[320];
    unsigned char armed;
    unsigned char ready;
    unsigned char stage;
};

extern const VirtualSlot matrixCameraDispatch[];

extern "C" {
void *constructVariableCameraBase(void *camera);
void destroyVariableCameraBase(void *camera, int flags);
void *__tf18VariableCameraBase(void);
extern int __ti18VariableCameraBase[3];
}

float raceSine(float angle);

MatrixCameraState *initMatrixCamera(MatrixCameraState *camera) {
    constructVariableCameraBase(camera);
    camera->dispatch = matrixCameraDispatch;
    camera->seed = 0x87654321;
    camera->mode = 5;
    camera->previousMode = 5;
    return camera;
}

extern "C" void releaseMatrixCamera(void *camera, int flags) {
    MatrixCameraState *state = reinterpret_cast<MatrixCameraState *>(camera);
    state->dispatch = matrixCameraDispatch;
    destroyVariableCameraBase(camera, flags);
}

void MatrixCameraView::start(void *course) {
    methods[24].invoke((char *)this + methods[24].adjustment, course, 0.0f);
}

void MatrixShot::start(ShotState *, float seconds) {
    float span = seconds;
    seed = (int)shotRandomSeed();
    scale = 1.0f;
    zoom = 1.0f / raceTangent(0.47996554f);
    range = 100.0f;
    elapsed = 0;
    pdistd::nextRandom(&seed);
    distance = pdistd::randFloat01(&seed) * 5.0f;
    pdistd::nextRandom(&seed);
    yaw = 0.0f + (pdistd::randFloat01(&seed) - 0.5f) * 30.0f * 2.0f;
    if (span > 3.0f) span = 3.0f;
    pdistd::nextRandom(&seed);
    sweep = pdistd::randFloat01(&seed) * 220.0f * span + 100.0f;
    pdistd::nextRandom(&seed);
    direction = 1.0f;
    if (pdistd::randFloat01(&seed) < 0.5f) direction = -1.0f;
    pdistd::nextRandom(&seed);
    toX = pdistd::randFloat01(&seed) - 0.5f;
    pdistd::nextRandom(&seed);
    fromX = pdistd::randFloat01(&seed) * 3.0f - 1.5f;
    pdistd::nextRandom(&seed);
    toZ = pdistd::randFloat01(&seed) - 0.5f;
    pdistd::nextRandom(&seed);
    fromZ = pdistd::randFloat01(&seed) * 3.0f - 1.5f;
    pdistd::nextRandom(&seed);
    height = pdistd::randFloat01(&seed) + 0.1f;
    pdistd::nextRandom(&seed);
    rise = pdistd::randFloat01(&seed) * 2.0f;
    pdistd::nextRandom(&seed);
    fov = 55.0f + pdistd::randFloat01(&seed) * 30.0f - 15.0f;
    zoom = 1.0f / raceTangent(fov * 0.5f * 6.2831855f / 360.0f);
    pdistd::nextRandom(&seed);
    roll = pdistd::randFloat01(&seed) * 40.0f - 20.0f;
    if (seconds < 0.01f) seconds = 0.01f;
    duration = seconds;
    remaining = seconds;
    grounded = 0;
    updated = 0;
    stopped = 0;
}

ee_u64 advanceMatrixShotTrigger(unsigned int param_0) {
    struct MatrixShotTriggerState *val_1;
    unsigned int val_2;
    bool val_3;
    unsigned char val_4;

    val_1 = (struct MatrixShotTriggerState *)param_0;
    val_2 = (unsigned int)val_1 + 322;
    val_3 = (ee_s64)(signed char)*(unsigned char *)(unsigned char *)val_2 < 1;
    val_4 = *(unsigned char *)(unsigned char *)val_2;
    if (!val_3) {
        return 0;
    }
    if (val_1->ready != 0 && val_1->armed != 0) {
        *(unsigned char *)(unsigned char *)val_2 = (unsigned int)val_4 + 1;
        return 1;
    }
    return 0;
}

float easeMatrixCameraAngle(float param_0) {
    float val_1, val_2, val_3;

    val_1 = param_0 / 90.0f;
    if (val_1 < 0.0f) {
        val_1 = 0.0f;
    }
    if (1.0f < val_1) {
        val_1 = 1.0f;
    }
    val_2 = val_1 * 0.12857151f;
    val_3 = (val_2 + -0.557143f) * val_1;
    return (val_3 + 1.4285715f) * val_1 * 90.0f;
}

/* Circles the car while easing between two offsets, lifted clear of the ground. */
int MatrixShot::update(ShotRace *race, void *, ShotState *shot) {
    if (stopped) return 1;
    MapCar *car = shot->targets[0]->car;
    remaining -= 1.0f / raceFramesPerSecond;
    float left = remaining;
    if (left > duration) left = duration;
    if (left < 0.0f) left = 0.0f;
    float t = 1.0 - (duration - left) / duration;

    float size = car->frontExtent + car->centerOffset;
    float rear = car->rearExtent - car->centerOffset;
    float width = car->width;
    if (size < rear) size = rear;
    if (size < width) size = width;
    float boom = size + 0.2f + distance;
    if (boom + toZ - 0.2f < size) toZ = 1.0f;

    float lift = height + rise * t;
    float heading = normalizeShotHeading(yaw + sweep * t * direction);
    switch ((int)heading / 90) {
    case 0:
        heading = easeMatrixCameraAngle(heading);
        break;
    case 4:
        heading = easeMatrixCameraAngle(heading - 360.0f);
        break;
    case 1:
        heading = 180.0f - easeMatrixCameraAngle(180.0f - heading);
        break;
    case 2:
        heading = easeMatrixCameraAngle(heading - 180.0f) + 180.0f;
        break;
    case 3:
        heading = 360.0f - easeMatrixCameraAngle(360.0f - heading);
        break;
    }

    bool raised = false;
    bool missed = true;
    float pitch = courseCameraPitch(boom, -lift, 0.0f);
    float tilt = fov / 3.0f * 0.4f;
    pitch -= tilt * raceSine(pitch * 3.1415927f / 180.0f);
    float x = toX + (fromX - toX) * t;
    float z = toZ + (fromZ - toZ) * t;
    float bank = roll;
    float origin[4], plane[4], position[4];
    int hint;

    int enabled = disableInterrupts();
    pglPushMatrix();
    pglLoadIdentity();
    pglRotateZ(bank);
    pglRotateX(pitch);
    translateModel(0.0f, -lift, -boom);
    gt2k_menu::setCameraParamFloat(heading);
    translateModel(-x, 0.0f, -z);
    gt2k_menu::setCameraParamFloat(-car->heading(0.0f) * 57.29578f);
    float carX = -car->positionX(0.0f);
    float carY = -car->positionY(0.0f);
    float carZ = -car->positionZ(0.0f);
    translateModel(carX, carY, carZ);
    pglStoreMatrix(matrix);

    hint = -1;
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
    if (hint >= 0) {
        missed = false;
        if (plane[1] != 0.0f) {
            position[1] = -(position[0] * plane[0] + position[2] * plane[2] + plane[3]) / plane[1] + 0.2f;
            if (origin[1] < position[1]) {
                raised = true;
                lift = lift + position[1] - origin[1];
            }
        }
    }
    if (raised) {
        pglLoadIdentity();
        pglRotateZ(bank);
        pglRotateX(pitch);
        translateModel(0.0f, -lift, -boom);
        gt2k_menu::setCameraParamFloat(heading);
        translateModel(-x, 0.0f, -z);
        gt2k_menu::setCameraParamFloat(-car->heading(0.0f) * 57.29578f);
        float raisedX = -car->positionX(0.0f);
        float raisedY = -car->positionY(0.0f);
        float raisedZ = -car->positionZ(0.0f);
        translateModel(raisedX, raisedY, raisedZ);
        pglStoreMatrix(matrix);
    }
    pglPopMatrix();
    if (enabled) EI();

    range = EeMath::sqrt(boom * boom + lift * lift + 0.0f);
    grounded = !missed;
    updated = 1;
    return 1;
}

int matrixCameraReturnThree(void) { return 3; }

int matrixCameraReturnBufSize(void) { return 16384; }

ee_u64 matrixCameraChangeReason(void) {
    return 0;
}

unsigned matrixTargetIndex(MatrixCameraState *, void *, const CameraTarget *target) {
    return reinterpret_cast<const ShotState *>(target)->changed;
}

extern "C" void applyMatrixFrustum(ZoomProjection *camera, const float *frustum) {
    applyZoom(camera, frustum);
}

void applyMatrixCameraMatrix(unsigned int param_0, ee_u64 param_1, uint128_t param_2) {
    pglMultiplyMatrix((const float *)(param_0 + 64));
    return;
}

ee_u64 matrixCameraTriggerState(unsigned int param_0) {
    return (signed char)*(unsigned char *)(unsigned char *)(param_0 + 322);
}

void setMatrixCameraScale(unsigned int param_0, float param_1) {
    *(float *)(unsigned char *)(param_0 + 316) = param_1;
    return;
}

float matrixCameraWeight(void) {
    return 1.0f;
}

ee_u64 matrixCameraCanCut(void) {
    return 0;
}

ee_u64 matrixCameraInTransition(void) {
    return 1;
}

ee_u64 matrixCameraIsVisible(void) {
    return 1;
}

ee_u64 matrixCameraIsActive(void) {
    return 1;
}

int matrixCameraReturnNegOne(void) { return -1; }

__asm__(".comm __ti12MatrixCamera,12,8");

extern "C" {
extern int __ti12MatrixCamera[3];
void *__tf12MatrixCamera(void);

void slot___tf12MatrixCamera() __asm__("__tf12MatrixCamera");
void slot_releaseMatrixCamera() __asm__("releaseMatrixCamera");
void slot_raceCameraBaseNoop() __asm__("raceCameraBaseNoop");
void slot_applyMatrixCameraMatrix__FUiUlUI80() __asm__("applyMatrixCameraMatrix__FUiUlUI80");
void slot_readVariableCameraPosX__FUi() __asm__("readVariableCameraPosX__FUi");
void slot_readVariableCameraPosY__FUi() __asm__("readVariableCameraPosY__FUi");
void slot_readVariableCameraPosZ__FUi() __asm__("readVariableCameraPosZ__FUi");
void slot_cameraBaseStoreProjectionMatrix() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseStoreViewMatrix() __asm__("cameraBaseStoreViewMatrix");
void slot_start__16MatrixCameraViewPv() __asm__("start__16MatrixCameraViewPv");
void slot_matrixCameraReturnThree__Fv() __asm__("matrixCameraReturnThree__Fv");
void slot_matrixCameraReturnBufSize__Fv() __asm__("matrixCameraReturnBufSize__Fv");
void slot_applyMatrixFrustum() __asm__("applyMatrixFrustum");
void slot_update__10MatrixShotP8ShotRacePvP9ShotState() __asm__("update__10MatrixShotP8ShotRacePvP9ShotState");
void slot_matrixCameraReturnNegOne__Fv() __asm__("matrixCameraReturnNegOne__Fv");
void slot_matrixCameraIsActive__Fv() __asm__("matrixCameraIsActive__Fv");
void slot_matrixCameraChangeReason__Fv() __asm__("matrixCameraChangeReason__Fv");
void slot_matrixTargetIndex__FP17MatrixCameraStatePvPC12CameraTarget() __asm__("matrixTargetIndex__FP17MatrixCameraStatePvPC12CameraTarget");
void slot_matrixCameraIsVisible__Fv() __asm__("matrixCameraIsVisible__Fv");
void slot_matrixCameraInTransition__Fv() __asm__("matrixCameraInTransition__Fv");
void slot_raceCameraBaseStubZeroA__Fv() __asm__("raceCameraBaseStubZeroA__Fv");
void slot_matrixCameraCanCut__Fv() __asm__("matrixCameraCanCut__Fv");
void slot_matrixCameraWeight__Fv() __asm__("matrixCameraWeight__Fv");
void slot_raceCameraBaseStubZeroB__Fv() __asm__("raceCameraBaseStubZeroB__Fv");
void slot_start__10MatrixShotP9ShotStatef() __asm__("start__10MatrixShotP9ShotStatef");
}

extern const VirtualSlot matrixCameraDispatch[] = {
    VIRTUAL_SLOT(__tf12MatrixCamera),
    VIRTUAL_SLOT(releaseMatrixCamera),
    VIRTUAL_SLOT(raceCameraBaseNoop),
    VIRTUAL_SLOT(applyMatrixCameraMatrix__FUiUlUI80),
    VIRTUAL_SLOT(readVariableCameraPosX__FUi),
    VIRTUAL_SLOT(readVariableCameraPosY__FUi),
    VIRTUAL_SLOT(readVariableCameraPosZ__FUi),
    VIRTUAL_SLOT(cameraBaseStoreProjectionMatrix),
    VIRTUAL_SLOT(cameraBaseStoreViewMatrix),
    VIRTUAL_SLOT(start__16MatrixCameraViewPv),
    VIRTUAL_SLOT(matrixCameraReturnThree__Fv),
    VIRTUAL_SLOT(matrixCameraReturnBufSize__Fv),
    VIRTUAL_SLOT(applyMatrixFrustum),
    VIRTUAL_SLOT(update__10MatrixShotP8ShotRacePvP9ShotState),
    VIRTUAL_SLOT(matrixCameraReturnNegOne__Fv),
    VIRTUAL_SLOT(matrixCameraIsActive__Fv),
    VIRTUAL_SLOT(matrixCameraChangeReason__Fv),
    VIRTUAL_SLOT(matrixTargetIndex__FP17MatrixCameraStatePvPC12CameraTarget),
    VIRTUAL_SLOT(matrixCameraIsVisible__Fv),
    VIRTUAL_SLOT(matrixCameraInTransition__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroA__Fv),
    VIRTUAL_SLOT(matrixCameraCanCut__Fv),
    VIRTUAL_SLOT(matrixCameraWeight__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroB__Fv),
    VIRTUAL_SLOT(start__10MatrixShotP9ShotStatef),
};

extern "C" void *__tf12MatrixCamera(void) {
    if (!__ti12MatrixCamera[0]) {
        __tf18VariableCameraBase();
        __rtti_si(__ti12MatrixCamera, "12MatrixCamera", __ti18VariableCameraBase);
    }
    return __ti12MatrixCamera;
}
