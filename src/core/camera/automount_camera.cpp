#include "gt3/compiler.h"
#include "core/camera/automatic_shot.h"
#include "core/camera/lap_shot.h"
#include "core/camera/rotation_damper.h"
#include "core/camera/variable_camera_base.h"
#include "core/camera/zoom_projection.h"
#include "core/camera/zoom_projection_types.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/pgl_matrix.h"
#include "core/race/dynamics_conductor.h"
#include "core/system/pdi_math.h"
#include "core/system/pdistd_random.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/system/rtti_runtime.h"

void MountOffset::clear() {
    target = 0.0f;
    position = 0.0f;
    velocity = 0.0f;
}

extern "C" void stepMountSwayTarget(MountOffset *offset, unsigned int *rng) {
    pdistd::nextRandom(rng);
    if (pdistd::randFloat01(rng) < 0.1f) {
        pdistd::nextRandom(rng);
        offset->target = pdistd::randFloat01(rng) * 256.0f - 128.0f;
    }
}

float mountOffsetNormalized(unsigned int param_0) {
    return *(float *)(unsigned char *)(unsigned int)param_0 * 0.0078125f;
}

extern "C" void stepMountSwaySpring(MountOffset *offset, unsigned int *rng, float gain) {
    stepMountSwayTarget(offset, rng);
    float pos = offset->position;
    float target = offset->target;
    float vel = offset->velocity;
    vel += (gain * (target - pos) + vel * -10.0f) / VideoFrameRate;
    offset->velocity = vel;
    offset->position = pos + vel / VideoFrameRate;
}

extern "C" void destroyVariableCameraBase(void *camera, int flags);

extern "C" void *constructVariableCameraBase(void *camera);

extern "C" void *constructAutomountCamera(void *camera) {
    extern const VirtualSlot automountCameraDispatch[];
    VariableCameraBaseState *c = reinterpret_cast<VariableCameraBaseState *>(camera);
    constructVariableCameraBase(c);
    c->dispatch = automountCameraDispatch;
    c->seed = 0x87654321;
    c->type = 5;
    c->subtype = 5;
    return c;
}

extern "C" void destroyAutomountCamera(void *camera, int flags) {
    extern const VirtualSlot automountCameraDispatch[];
    VariableCameraBaseState *c = reinterpret_cast<VariableCameraBaseState *>(camera);
    c->dispatch = automountCameraDispatch;
    destroyVariableCameraBase(camera, flags);
}

extern "C" void startAutomountCameraDefault(void *camera, void *course) {
    const VirtualSlot *vt = *reinterpret_cast<const VirtualSlot **>(camera);
    reinterpret_cast<void (*)(void *, void *, float)>(vt[24].function)(
        reinterpret_cast<char *>(camera) + vt[24].adjust, course, 0.0f);
}

extern "C" void start__7LapShotPvf(void *camera, void *course, float param) {
    LapShot *c = reinterpret_cast<LapShot *>(camera);
    c->seed = (int)shotRandomSeed();
    c->ZoomProjection::scale = 1.0f;
    c->inCameraRange = 0;
    c->zoom = 1.0f / raceTangent(70.0f * 0.5f * 6.2831855f / 360.0f);
    c->active = 0;
    c->range = 100.0f;
    c->pitchSway.clear();
    c->yawSway.clear();
    c->sideSway.clear();
    c->forwardSway.clear();
    pdistd::nextRandom(&c->seed);
    float rad = pdistd::randFloat01(&c->seed) * 8.0f + 1.0f;
    pdistd::nextRandom(&c->seed);
    float ang = pdistd::randFloat01(&c->seed) * 6.2831855f;
    c->boom[0] = rad * raceSine(ang);
    c->boom[2] = rad * raceCosine(ang);
    pdistd::nextRandom(&c->seed);
    c->boom[1] = pdistd::randFloat01(&c->seed) * 4.0f + 3.0f;
    pdistd::nextRandom(&c->seed);
    float fov = pdistd::randFloat01(&c->seed) * 30.0f + 70.0f - 15.0f;
    c->fov = fov;
    c->zoom = 1.0f / raceTangent(fov * 0.5f * 6.2831855f / 360.0f);
    pdistd::nextRandom(&c->seed);
    c->roll = pdistd::randFloat01(&c->seed) * 40.0f - 20.0f;
}

int LapShot::update(ShotRace *race, void *, ShotState *shot) {
    inCameraRange = 0;
    // The course keeps its data pointer first.
    CourseData *course = *reinterpret_cast<CourseData **>(race->course);
    if (course->cameras->intersects(shot->progress, shot->progress + 1.0f, 1))
        inCameraRange = 1;
    MapCar *car = shot->targets[0]->car;
    stepMountSwaySpring(&pitchSway, &seed, 18.0f);
    stepMountSwaySpring(&yawSway, &seed, 18.0f);
    stepMountSwaySpring(&sideSway, &seed, 5.0f);
    stepMountSwaySpring(&forwardSway, &seed, 5.0f);
    int enabled = disableInterrupts();
    pglPushMatrix();
    pglLoadIdentity();
    float x = boom[0] + sideSway.level() * 2.0f - 1.0f;
    float y = boom[1];
    float z = boom[2] + forwardSway.level() * 2.0f - 1.0f;
    float sway = fov / 7.0f;
    float pitch = pitchSway.level() * sway - sway * 0.5f;
    float yaw = yawSway.level() * sway - sway * 0.5f;
    gt2k_menu::setCameraParamFloat(yaw);
    pglRotateX(pitch);
    float aimPitch = courseCameraPitch(-boom[0], -boom[1], -boom[2]);
    float aimYaw = courseCameraYaw(-boom[0], -boom[1], -boom[2]);
    pglRotateZ(roll);
    pglRotateX(aimPitch);
    gt2k_menu::setCameraParamFloat(aimYaw);
    translateModel(-x, -y, -z);
    float distance = EeMath::sqrt(x * x + y * y + z * z);
    gt2k_menu::setCameraParamFloat(-car->heading(0.0f) * 57.29578f);
    float carX = -car->positionX(0.0f);
    float carY = -car->positionY(0.0f);
    float carZ = -car->positionZ(0.0f);
    translateModel(carX, carY, carZ);
    range = distance;
    pglStoreMatrix(matrix);
    pglPopMatrix();
    if (enabled) EI();
    return 1;
}

int cameraStubReturnThreeTwo ( void ) { return 3 ; }

ee_u64 automountCameraFlags(unsigned int param_0) {
    return (short)*(unsigned short *)(unsigned char *)(param_0 + 6);
}

ee_u64 automountCameraChangeReason(unsigned int param_0) {
    return *(unsigned char * *)(unsigned char *)(param_0 + 288) == 0 ? 0 : 2;
}

#ifndef EE_UINT128_TYPEDEF
#define EE_UINT128_TYPEDEF
typedef unsigned int uint128_t __attribute__((mode(TI)));
#endif

extern "C" int automountCameraTargetFlags(void *camera, void *race, void *car) {
    return *(unsigned short *)((char *)car + 52);
}

extern "C" void applyAutomountCameraFrustum(void *camera, float *frustum) {
    VariableCameraBaseState *state = reinterpret_cast<VariableCameraBaseState *>(camera);
    float zoom = state->zoom[0];
    setCameraFrustum(frustum[0], frustum[1], frustum[3], frustum[2], frustum[4], frustum[5], frustum[6] * zoom);
    applyCameraMipmapLod(reinterpret_cast<ZoomProjection *>(camera), state->zoom[0]);
}

void applyAutomountCameraMatrix(unsigned int param_0, ee_u64 param_1, uint128_t param_2) {
    pglMultiplyMatrix((const float *)(param_0 + 64));
    return;
}

float automountCameraWeight(void) {
    return 0.0f;
}

ee_u64 automountCameraCanCut(void) {
    return 0;
}

ee_u64 automountCameraInTransition(void) {
    return 1;
}

ee_u64 automountCameraIsVisible(void) {
    return 1;
}

ee_u64 automountCameraIsActive(void) {
    return 0;
}

int cameraStubReturnNegOneOne ( void ) { return - 1 ; }

__asm__(".comm __ti15AutomountCamera,12,8");

extern "C" {
void *__tf18VariableCameraBase(void);
extern int __ti18VariableCameraBase[3];
extern int __ti15AutomountCamera[3];
void *__tf15AutomountCamera(void);

void slot___tf15AutomountCamera() __asm__("__tf15AutomountCamera");
void slot_destroyAutomountCamera() __asm__("destroyAutomountCamera");
void slot_raceCameraBaseNoop() __asm__("raceCameraBaseNoop");
void slot_applyAutomountCameraMatrix__FUiUlUI80() __asm__("applyAutomountCameraMatrix__FUiUlUI80");
void slot_readVariableCameraPosX__FUi() __asm__("readVariableCameraPosX__FUi");
void slot_readVariableCameraPosY__FUi() __asm__("readVariableCameraPosY__FUi");
void slot_readVariableCameraPosZ__FUi() __asm__("readVariableCameraPosZ__FUi");
void slot_cameraBaseStoreProjectionMatrix() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseStoreViewMatrix() __asm__("cameraBaseStoreViewMatrix");
void slot_startAutomountCameraDefault() __asm__("startAutomountCameraDefault");
void slot_cameraStubReturnThreeTwo__Fv() __asm__("cameraStubReturnThreeTwo__Fv");
void slot_automountCameraFlags__FUi() __asm__("automountCameraFlags__FUi");
void slot_applyAutomountCameraFrustum() __asm__("applyAutomountCameraFrustum");
void slot_update__7LapShotP8ShotRacePvP9ShotState() __asm__("update__7LapShotP8ShotRacePvP9ShotState");
void slot_cameraStubReturnNegOneOne__Fv() __asm__("cameraStubReturnNegOneOne__Fv");
void slot_automountCameraIsActive__Fv() __asm__("automountCameraIsActive__Fv");
void slot_automountCameraChangeReason__FUi() __asm__("automountCameraChangeReason__FUi");
void slot_automountCameraTargetFlags() __asm__("automountCameraTargetFlags");
void slot_automountCameraIsVisible__Fv() __asm__("automountCameraIsVisible__Fv");
void slot_automountCameraInTransition__Fv() __asm__("automountCameraInTransition__Fv");
void slot_raceCameraBaseStubZeroA__Fv() __asm__("raceCameraBaseStubZeroA__Fv");
void slot_automountCameraCanCut__Fv() __asm__("automountCameraCanCut__Fv");
void slot_automountCameraWeight__Fv() __asm__("automountCameraWeight__Fv");
void slot_raceCameraBaseStubZeroB__Fv() __asm__("raceCameraBaseStubZeroB__Fv");
void slot_start__7LapShotPvf() __asm__("start__7LapShotPvf");
}

extern const VirtualSlot automountCameraDispatch[] = {
    VIRTUAL_SLOT(__tf15AutomountCamera),
    VIRTUAL_SLOT(destroyAutomountCamera),
    VIRTUAL_SLOT(raceCameraBaseNoop),
    VIRTUAL_SLOT(applyAutomountCameraMatrix__FUiUlUI80),
    VIRTUAL_SLOT(readVariableCameraPosX__FUi),
    VIRTUAL_SLOT(readVariableCameraPosY__FUi),
    VIRTUAL_SLOT(readVariableCameraPosZ__FUi),
    VIRTUAL_SLOT(cameraBaseStoreProjectionMatrix),
    VIRTUAL_SLOT(cameraBaseStoreViewMatrix),
    VIRTUAL_SLOT(startAutomountCameraDefault),
    VIRTUAL_SLOT(cameraStubReturnThreeTwo__Fv),
    VIRTUAL_SLOT(automountCameraFlags__FUi),
    VIRTUAL_SLOT(applyAutomountCameraFrustum),
    VIRTUAL_SLOT(update__7LapShotP8ShotRacePvP9ShotState),
    VIRTUAL_SLOT(cameraStubReturnNegOneOne__Fv),
    VIRTUAL_SLOT(automountCameraIsActive__Fv),
    VIRTUAL_SLOT(automountCameraChangeReason__FUi),
    VIRTUAL_SLOT(automountCameraTargetFlags),
    VIRTUAL_SLOT(automountCameraIsVisible__Fv),
    VIRTUAL_SLOT(automountCameraInTransition__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroA__Fv),
    VIRTUAL_SLOT(automountCameraCanCut__Fv),
    VIRTUAL_SLOT(automountCameraWeight__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroB__Fv),
    VIRTUAL_SLOT(start__7LapShotPvf),
};

extern "C" void *__tf15AutomountCamera(void) {
    if (!__ti15AutomountCamera[0]) {
        __tf18VariableCameraBase();
        __rtti_si(__ti15AutomountCamera, "15AutomountCamera", __ti18VariableCameraBase);
    }
    return __ti15AutomountCamera;
}
