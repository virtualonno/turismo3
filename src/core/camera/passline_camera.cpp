#include "core/camera/automatic_shot.h"
#include "core/camera/starting_shot.h"
#include "core/camera/variable_camera_base.h"
#include "core/camera/zoom_projection.h"
#include "core/camera/zoom_projection_types.h"
#include "core/system/virtual_slot.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/pgl_matrix.h"
#include "core/race/car_physics.h"
#include "core/race/race_course.h"
#include "core/race/race_entry.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/system/rtti_runtime.h"

extern "C" void *constructVariableCameraBase(void *camera);
extern "C" void destroyVariableCameraBase(void *camera, int flags);

extern const VirtualSlot passlineCameraDispatch[];

struct PasslineCameraState {
    const VirtualSlot *vtable;
    signed char mode;
    signed char previousMode;
    short flags;
    char viewHeader[120];
    float scale;
    float previousScale;
    float zoom;
    char viewVectors[80];
    int active;
    char timingState[20];
    int splineId;
    char courseReserved[8];
    void *spline;
    short segment;
    short segmentReserved;
    float progress;
};

extern "C" void *constructPasslineCamera(void *camera) {
    PasslineCameraState *c = (PasslineCameraState *)camera;
    constructVariableCameraBase(c);
    c->vtable = passlineCameraDispatch;
    c->mode = 1;
    c->previousMode = 1;
    return c;
}

extern "C" void destroyPasslineCamera(void *camera, int flags) {
    VariableCameraBaseState *c = reinterpret_cast<VariableCameraBaseState *>(camera);
    c->dispatch = passlineCameraDispatch;
    destroyVariableCameraBase(camera, flags);
}

extern "C" void startPasslineCameraDefault(void *camera, void *target) {
    struct Entry {
        short delta, index;
        void (*call)(void *, void *, int);
    };
    struct Cam {
        Entry *vtable;
    };
    Cam *c = (Cam *)camera;
    c->vtable[24].call((char *)c + c->vtable[24].delta, target, 0);
}

extern "C" void startPasslineCameraSpline(void *camera, void *course, int splineId) {
    PasslineCameraState *c = (PasslineCameraState *)camera;
    c->splineId = splineId;
    c->spline = 0;
    if (splineId) {
        c->spline = RaceCourse::startTable->entries;
    }
    c->scale = 1.0f;
    c->zoom = 1.428148f;
    c->active = 0;
    c->progress = 0.0f;
}

extern "C" int updateStartingPath(StartingShot *view, ShotRace *, void *, StartCameraPose *, CameraLapHistory *) {
    float end = 1.0f;
    int active = 1;
    if (!view->active) {
        active = 0;
        view->active = 1;
    }
    CameraPath *path = view->path;
    float t = view->progress;
    if (t < 0.0f) t = 0.0f;
    if (t > end) t = end;
    float x = path->eye[0]->evaluate(t);
    float y = path->eye[1]->evaluate(t);
    float z = path->eye[2]->evaluate(t);
    float dx = path->target[0]->evaluate(t);
    float dy = path->target[1]->evaluate(t);
    float dz = path->target[2]->evaluate(t);
    dx -= x;
    dy -= y;
    dz -= z;
    float pitch = courseCameraPitch(dx, dy, dz);
    float yaw = courseCameraYaw(dx, dy, dz);
    float distance = EeMath::sqrt(dx * dx + dy * dy + dz * dz);
    float roll = 0.0f;
    float zoom;
    if (path->flags & 0x10) zoom = distance * path->zoom->evaluate(0.0f);
    else zoom = path->zoom->evaluate(t);
    if (zoom > path->maxZoom) zoom = path->maxZoom;
    if (zoom < path->minZoom) zoom = path->minZoom;
    view->range = distance;
    view->zoom = zoom;
    int enabled = disableInterrupts();
    pglPushMatrix();
    pglLoadIdentity();
    pglRotateZ(roll);
    pglRotateX(pitch);
    gt2k_menu::setCameraParamFloat(yaw + 180.0f);
    translateModel(x, -y, z);
    pglStoreMatrix(view->matrix);
    pglPopMatrix();
    if (enabled) EI();
    int flags = 0;
    if (path->depth[0] > 0.0f) flags |= 0x2000;
    if (path->depth[1] > 0.0f) flags |= 0x4000;
    if (path->depth[2] > 0.0f) flags |= 0x8000;
    view->flags = flags;
    return active;
}

int cameraStubReturnThreeOne ( void ) { return 3 ; }

unsigned long passlineCameraFlags(unsigned int camera) {
    return reinterpret_cast<const PasslineCameraState *>(camera)->flags;
}

#ifndef EE_UINT128_TYPEDEF
#define EE_UINT128_TYPEDEF
typedef unsigned int uint128_t __attribute__((mode(TI)));
#endif

extern "C" void applyPasslineCameraFrustum(void *camera, const float *frustum) {
    VariableCameraBaseState *state = reinterpret_cast<VariableCameraBaseState *>(camera);
    float zoom = state->zoom[0];
    setCameraFrustum(frustum[0], frustum[1], frustum[3], frustum[2], frustum[4], frustum[5], frustum[6] * zoom);
    applyCameraMipmapLod(reinterpret_cast<ZoomProjection *>(camera), state->zoom[0]);
}

void applyPasslineCameraMatrix(unsigned int camera, unsigned long, uint128_t) {
    pglMultiplyMatrix(reinterpret_cast<const VariableCameraBaseState *>(camera)->matrix);
}

float passlineCameraTime(unsigned int camera) {
    return reinterpret_cast<const PasslineCameraState *>(camera)->progress;
}

void setPasslineCameraTime(unsigned int camera, float progress) {
    reinterpret_cast<PasslineCameraState *>(camera)->progress = progress;
}

unsigned long passlineCameraSegment(unsigned int camera) {
    return reinterpret_cast<const PasslineCameraState *>(camera)->segment;
}

unsigned long passlineCameraSplineId(unsigned int camera) {
    return reinterpret_cast<const PasslineCameraState *>(camera)->splineId;
}

unsigned long passlineCameraSplinePtr(unsigned int camera) {
    return (int)reinterpret_cast<const PasslineCameraState *>(camera)->spline;
}

float passlineCameraWeight(void) {
    return 0.0f;
}

extern "C" int passlineCameraCanCut(void) { return 0; }

extern "C" int passlineCameraInTransition(void) { return 1; }

extern "C" int passlineCameraIsVisible(void) { return 1; }

extern "C" int passlineCameraIsOutside(void) { return 0; }

extern "C" int passlineCameraChangeReason(void) { return 0; }

extern "C" int passlineCameraIsActive(void) { return 0; }

extern "C" int passlineCameraSelectedIndex(void) { return -1; }

__asm__(".comm __ti14PasslineCamera,12,8");

extern "C" {
void *__tf18VariableCameraBase(void);
extern int __ti18VariableCameraBase[3];
extern int __ti14PasslineCamera[3];
void *__tf14PasslineCamera(void);

void slot___tf14PasslineCamera() __asm__("__tf14PasslineCamera");
void slot_destroyPasslineCamera() __asm__("destroyPasslineCamera");
void slot_raceCameraBaseNoop() __asm__("raceCameraBaseNoop");
void slot_applyPasslineCameraMatrix__FUiUlUI80() __asm__("applyPasslineCameraMatrix__FUiUlUI80");
void slot_readVariableCameraPosX__FUi() __asm__("readVariableCameraPosX__FUi");
void slot_readVariableCameraPosY__FUi() __asm__("readVariableCameraPosY__FUi");
void slot_readVariableCameraPosZ__FUi() __asm__("readVariableCameraPosZ__FUi");
void slot_cameraBaseStoreProjectionMatrix() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseStoreViewMatrix() __asm__("cameraBaseStoreViewMatrix");
void slot_startPasslineCameraDefault() __asm__("startPasslineCameraDefault");
void slot_cameraStubReturnThreeOne__Fv() __asm__("cameraStubReturnThreeOne__Fv");
void slot_passlineCameraFlags__FUi() __asm__("passlineCameraFlags__FUi");
void slot_applyPasslineCameraFrustum() __asm__("applyPasslineCameraFrustum");
void slot_updateStartingPath() __asm__("updateStartingPath");
void slot_passlineCameraSelectedIndex() __asm__("passlineCameraSelectedIndex");
void slot_passlineCameraIsActive() __asm__("passlineCameraIsActive");
void slot_passlineCameraChangeReason() __asm__("passlineCameraChangeReason");
void slot_passlineCameraIsOutside() __asm__("passlineCameraIsOutside");
void slot_passlineCameraIsVisible() __asm__("passlineCameraIsVisible");
void slot_passlineCameraInTransition() __asm__("passlineCameraInTransition");
void slot_raceCameraBaseStubZeroA__Fv() __asm__("raceCameraBaseStubZeroA__Fv");
void slot_passlineCameraCanCut() __asm__("passlineCameraCanCut");
void slot_passlineCameraWeight__Fv() __asm__("passlineCameraWeight__Fv");
void slot_raceCameraBaseStubZeroB__Fv() __asm__("raceCameraBaseStubZeroB__Fv");
void slot_startPasslineCameraSpline() __asm__("startPasslineCameraSpline");
}

extern const VirtualSlot passlineCameraDispatch[] = {
    VIRTUAL_SLOT(__tf14PasslineCamera),
    VIRTUAL_SLOT(destroyPasslineCamera),
    VIRTUAL_SLOT(raceCameraBaseNoop),
    VIRTUAL_SLOT(applyPasslineCameraMatrix__FUiUlUI80),
    VIRTUAL_SLOT(readVariableCameraPosX__FUi),
    VIRTUAL_SLOT(readVariableCameraPosY__FUi),
    VIRTUAL_SLOT(readVariableCameraPosZ__FUi),
    VIRTUAL_SLOT(cameraBaseStoreProjectionMatrix),
    VIRTUAL_SLOT(cameraBaseStoreViewMatrix),
    VIRTUAL_SLOT(startPasslineCameraDefault),
    VIRTUAL_SLOT(cameraStubReturnThreeOne__Fv),
    VIRTUAL_SLOT(passlineCameraFlags__FUi),
    VIRTUAL_SLOT(applyPasslineCameraFrustum),
    VIRTUAL_SLOT(updateStartingPath),
    VIRTUAL_SLOT(passlineCameraSelectedIndex),
    VIRTUAL_SLOT(passlineCameraIsActive),
    VIRTUAL_SLOT(passlineCameraChangeReason),
    VIRTUAL_SLOT(passlineCameraIsOutside),
    VIRTUAL_SLOT(passlineCameraIsVisible),
    VIRTUAL_SLOT(passlineCameraInTransition),
    VIRTUAL_SLOT(raceCameraBaseStubZeroA__Fv),
    VIRTUAL_SLOT(passlineCameraCanCut),
    VIRTUAL_SLOT(passlineCameraWeight__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroB__Fv),
    VIRTUAL_SLOT(startPasslineCameraSpline),
};

extern "C" void *__tf14PasslineCamera(void) {
    if (!__ti14PasslineCamera[0]) {
        __tf18VariableCameraBase();
        __rtti_si(__ti14PasslineCamera, "14PasslineCamera", __ti18VariableCameraBase);
    }
    return __ti14PasslineCamera;
}
