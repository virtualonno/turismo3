#include "core/camera/automatic_shot.h"
#include "core/camera/starting_shot.h"
#include "core/graphics/pgl_matrix.h"
#include "core/race/car_physics.h"
#include "core/race/race_course.h"
#include "core/race/race_entry.h"
#include "core/system/virtual_slot.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/system/rtti_runtime.h"

extern "C" void pglLoadMatrix(const float *matrix);
extern "C" void *constructPasslineCamera(void *camera);
extern "C" void destroyPasslineCamera(void *camera, int flags);
extern "C" void startPasslineCameraSpline(void *camera, void *course, int splineId);

extern "C" {
void slot_raceCameraBaseNoop() __asm__("raceCameraBaseNoop");
void slot_variableCameraPosX() __asm__("readVariableCameraPosX__FUi");
void slot_variableCameraPosY() __asm__("readVariableCameraPosY__FUi");
void slot_variableCameraPosZ() __asm__("readVariableCameraPosZ__FUi");
void slot_cameraBaseBuildMatrixA() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseBuildMatrixB() __asm__("cameraBaseStoreViewMatrix");
void slot_raceCameraBaseStubZeroA__Fv() __asm__("raceCameraBaseStubZeroA__Fv");
void slot_raceCameraBaseStubZeroB__Fv() __asm__("raceCameraBaseStubZeroB__Fv");
void slot___tf14StartingCamera() __asm__("__tf14StartingCamera");
void slot_destroyStartingCamera() __asm__("releaseStartingCamera");
void slot_passlineCameraMultiplyMatrix() __asm__("applyPasslineCameraMatrix__FUiUlUI80");
void slot_startPasslineCameraDefault() __asm__("startPasslineCameraDefault");
void slot_cameraStubReturnThreeOne__Fv() __asm__("cameraStubReturnThreeOne__Fv");
void slot_passlineCameraFlags__FUi() __asm__("passlineCameraFlags__FUi");
void slot_applyPasslineCameraFrustum() __asm__("applyPasslineCameraFrustum");
void slot_updateStartingCamera() __asm__("updateStartingCamera");
void slot_startingCameraSelectedIndex() __asm__("startingCameraSelectedIndex");
void slot_passlineCameraIsActive() __asm__("passlineCameraIsActive");
void slot_passlineCameraChangeReason() __asm__("passlineCameraChangeReason");
void slot_passlineCameraIsOutside() __asm__("passlineCameraIsOutside");
void slot_passlineCameraIsVisible() __asm__("passlineCameraIsVisible");
void slot_passlineCameraInTransition() __asm__("passlineCameraInTransition");
void slot_passlineCameraCanCut() __asm__("passlineCameraCanCut");
void slot_passlineCameraWeight__Fv() __asm__("passlineCameraWeight__Fv");
void slot_startStartingCameraSpline() __asm__("startStartingCameraSpline");
}

extern const VirtualSlot startingCameraDispatch[] = {
    VIRTUAL_SLOT(__tf14StartingCamera),
    VIRTUAL_SLOT(destroyStartingCamera),
    VIRTUAL_SLOT(raceCameraBaseNoop),
    VIRTUAL_SLOT(passlineCameraMultiplyMatrix),
    VIRTUAL_SLOT(variableCameraPosX),
    VIRTUAL_SLOT(variableCameraPosY),
    VIRTUAL_SLOT(variableCameraPosZ),
    VIRTUAL_SLOT(cameraBaseBuildMatrixA),
    VIRTUAL_SLOT(cameraBaseBuildMatrixB),
    VIRTUAL_SLOT(startPasslineCameraDefault),
    VIRTUAL_SLOT(cameraStubReturnThreeOne__Fv),
    VIRTUAL_SLOT(passlineCameraFlags__FUi),
    VIRTUAL_SLOT(applyPasslineCameraFrustum),
    VIRTUAL_SLOT(updateStartingCamera),
    VIRTUAL_SLOT(startingCameraSelectedIndex),
    VIRTUAL_SLOT(passlineCameraIsActive),
    VIRTUAL_SLOT(passlineCameraChangeReason),
    VIRTUAL_SLOT(passlineCameraIsOutside),
    VIRTUAL_SLOT(passlineCameraIsVisible),
    VIRTUAL_SLOT(passlineCameraInTransition),
    VIRTUAL_SLOT(raceCameraBaseStubZeroA__Fv),
    VIRTUAL_SLOT(passlineCameraCanCut),
    VIRTUAL_SLOT(passlineCameraWeight__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroB__Fv),
    VIRTUAL_SLOT(startStartingCameraSpline),
};

extern "C" void *constructStartingCamera(void *camera) {
    struct Cam {
        const VirtualSlot *vtable;
        signed char f04;
        signed char f05;
    };
    Cam *c = (Cam *)camera;
    constructPasslineCamera(c);
    c->vtable = startingCameraDispatch;
    c->f04 = 3;
    c->f05 = 3;
    return c;
}

extern "C" void releaseStartingCamera(void *camera, int flags) {
    *(reinterpret_cast<const VirtualSlot **>(camera)) = startingCameraDispatch;
    destroyPasslineCamera(camera, flags);
}

extern "C" void startStartingCameraSpline(void *camera, void *course, int splineId) {
    struct Cam {
        char pad00[128];
        float f80;
        float pad84;
        float zoom;
        char pad8C[80];
        int active;
        char padE0[20];
        int fF4;
        char padF8[8];
        void *spline;
    };
    Cam *c = (Cam *)camera;
    startPasslineCameraSpline(c, course, splineId);
    c->fF4 = splineId;
    c->spline = 0;
    if (splineId) {
        c->spline = RaceCourse::startTable->entries;
    }
    c->f80 = 1.0f;
    c->zoom = 1.428148f;
    c->active = 0;
}

/* Runs the starting path over the ten seconds before the last second of the countdown,
   then places the path relative to the grid pose. */
extern "C" int updateStartingCamera(StartingShot *view, ShotRace *race, void *input, StartCameraPose *pose,
                                    CameraLapHistory *laps) {
    float progress = race->startDelay - raceFramesPerSecond;
    progress = 1.0f - progress / (raceFramesPerSecond * 10);
    if (progress > 1.0f) progress = 1.0f;
    if (progress < 0.0f) progress = 0.0f;
    view->progress = progress;
    updateStartingPath(view, race, input, pose, laps);
    const float radToDeg = 57.29578f;
    float x = pose->position[0];
    float y = pose->position[1];
    float z = pose->position[2];
    float yaw = pose->yaw;
    float pitch = pose->pitch;
    float roll = pose->roll;
    int enabled = disableInterrupts();
    pglPushMatrix();
    pglLoadMatrix(view->matrix);
    pglRotateZ(roll * radToDeg);
    pglRotateX(-pitch * radToDeg);
    gt2k_menu::setCameraParamFloat(-yaw * radToDeg);
    translateModel(-x, -y, -z);
    pglStoreMatrix(view->matrix);
    pglPopMatrix();
    if (enabled) EI();
    return 0;
}

extern "C" int startingCameraSelectedIndex(void) { return -1; }

__asm__(".comm __ti14StartingCamera,12,8");

extern "C" {
void *__tf14PasslineCamera(void);
extern int __ti14PasslineCamera[3];
extern int __ti14StartingCamera[3];

void *__tf14StartingCamera(void) {
    if (!__ti14StartingCamera[0]) {
        __tf14PasslineCamera();
        __rtti_si(__ti14StartingCamera, "14StartingCamera", __ti14PasslineCamera);
    }
    return __ti14StartingCamera;
}
}

