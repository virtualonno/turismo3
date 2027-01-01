#include <eetypes.h>
#include <new>
#include "ee_hw.h"
#include "core/camera/shot_bank.h"
#include "core/camera/variable_camera_base.h"
#include "core/camera/zoom_projection.h"
#include "core/camera/zoom_projection_types.h"
#include "core/graphics/pgl_matrix.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/virtual_slot.h"
#include "core/system/unit_arena_64.h"
#include "core/system/rtti_runtime.h"

extern "C" {
void slot___tf18VariableCameraBase() __asm__("__tf18VariableCameraBase");
void slot_destroyVariableCameraBase() __asm__("destroyVariableCameraBase");
void slot_raceCameraBaseNoop() __asm__("raceCameraBaseNoop");
void slot_variableCameraMultiplyMatrix() __asm__("applyVariableCameraMatrix__FUiUlUI80");
void slot_variableCameraPosX() __asm__("readVariableCameraPosX__FUi");
void slot_variableCameraPosY() __asm__("readVariableCameraPosY__FUi");
void slot_variableCameraPosZ() __asm__("readVariableCameraPosZ__FUi");
void slot_cameraBaseBuildMatrixA() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseBuildMatrixB() __asm__("cameraBaseStoreViewMatrix");
void slot___pure_virtual() __asm__("__pure_virtual");
void slot_variableCameraDefaultMode__Fv() __asm__("variableCameraDefaultMode__Fv");
void slot_variableCameraFlags__FUi() __asm__("variableCameraFlags__FUi");
void slot_applyVariableCameraFrustum() __asm__("applyVariableCameraFrustum");
void slot_variableCameraDefaultUpdate() __asm__("variableCameraDefaultUpdate");
void slot_raceCameraBaseStubZeroA__Fv() __asm__("raceCameraBaseStubZeroA__Fv");
void slot_raceCameraBaseStubZeroB__Fv() __asm__("raceCameraBaseStubZeroB__Fv");
}

extern const VirtualSlot variableCameraDispatch[];

extern "C" void destroyCameraBase(void *, int) __asm__("_$_10CameraBase");

extern "C" void *constructVariableCameraBase(void *camera) {
    VariableCameraBaseState *c = reinterpret_cast<VariableCameraBaseState *>(camera);
    c->dispatch = variableCameraDispatch;
    float *dist = c->distance;
    ShotVector *look = c->look;
    float *zoom = c->zoom;
    float *scale = c->scale;
    ShotVector *pos = c->position;
    for (int i = 0; i < 2; ++i) {
        pos->x = 0.0f;
        pos->y = 0.0f;
        pos->z = 0.0f;
        pos->w = 1.0f;
        *scale = 1.0f;
        *zoom = 1.0f;
        look->x = 0.0f;
        look->y = 0.0f;
        look->z = 0.0f;
        look->w = 0.0f;
        *dist = 1.0f;
        ++pos;
        ++look;
        ++scale;
        ++zoom;
        ++dist;
    }
    c->updated = 0;
    c->type = 0;
    c->flags = 0;
    c->active = 0;
    c->blendWeight = 0.0f;
    return c;
}

extern "C" void destroyVariableCameraBase(void *camera, int flags) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->dispatch = variableCameraDispatch;
    destroyCameraBase(camera, flags);
}

extern "C" int variableCameraDefaultUpdate(void) {
    pdistd::printf("---- not defined  camera update\n");
    return 1;
}

extern "C" int disableInterrupts();

extern "C" void stepVariableCamera(void *camera, void *race, void *input, void *car, void *extra) {
    VariableCameraBaseState *c = reinterpret_cast<VariableCameraBaseState *>(camera);
    int i;
    for (i = 1; i > 0; --i) {
            c->position[i] = c->position[i - 1];
        c->scale[i] = c->scale[i - 1];
        c->zoom[i] = c->zoom[i - 1];
            c->look[i] = c->look[i - 1];
            c->distance[i] = c->distance[i - 1];
    }
    c->updated = 1;
    if (c->timerOne > 0) {
        --c->timerOne;
    }
    if (c->timerTwo > 0) {
        --c->timerTwo;
    }
    int ret = reinterpret_cast<int (*)(void *, void *, void *, void *, void *)>(c->dispatch[13].function)(
        reinterpret_cast<char *>(c) + c->dispatch[13].adjust, race, input, car, extra);
    int ie = disableInterrupts();
    pglPushMatrix();
    pglLoadMatrix(c->matrix);
    pglInvertRigidMatrix();
    c->position[0].x = 0.0f;
    c->position[0].y = 0.0f;
    c->position[0].z = 0.0f;
    c->position[0].w = 1.0f;
    projectParticle(&c->position[0].x, &c->position[0].x);
    pglPopMatrix();
    if (ie) {
        ee_ei();
    }
    if (!ret) {
        for (i = 1; i > 0; --i) {
            c->position[i] = c->position[0];
            c->scale[i] = c->scale[0];
            c->zoom[i] = c->zoom[0];
            c->look[i] = c->look[0];
            c->distance[i] = c->distance[0];
        }
    }
}

unsigned long variableCameraDefaultMode(void) {
    return 3;
}

unsigned long variableCameraFlags(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->flags;
}

extern "C" void applyVariableCameraFrustum(void *camera, const float *frustum) {
    setCameraFrustum(frustum[0], frustum[1], frustum[3], frustum[2], frustum[4], frustum[5], frustum[6]);
    applyCameraMipmapLod(reinterpret_cast<ZoomProjection *>(camera), 1.428148f);
}

void applyVariableCameraMatrix(unsigned int camera, unsigned long, u_long128) {
    pglMultiplyMatrix(reinterpret_cast<const VariableCameraBaseState *>(camera)->matrix);
}

namespace pdistd { float logf(float x); }
extern "C" void pglTexParameter(int parameter, int value);

extern "C" void applyCameraMipmapLod(ZoomProjection *camera, float zoom) {
    float val = (-pdistd::logf(zoom)) * 1.442695f + (-0.69314718f);
    pglTexParameter(10, (int)(val * 256.0f));
}

unsigned long raceCameraBaseStubZeroB ( void ) { return 0 ; }

unsigned long raceCameraBaseStubZeroA ( void ) { return 0 ; }

float variableCameraBlendWeight(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->blendWeight;
}

void setVariableCameraBlendWeight(unsigned int camera, float weight) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->blendWeight = weight;
}

unsigned long variableCameraTimerTwo(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->timerTwo;
}

void setVariableCameraTimerTwo(unsigned int camera, unsigned int timer) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->timerTwo = timer;
}

unsigned long variableCameraShotCount(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->shotCount;
}

unsigned long variableCameraShotMode(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->shotMode;
}

extern "C" void setVariableCameraShotMode(void *camera, int mode, int count) {
    VariableCameraBaseState *state = (VariableCameraBaseState *)camera;
    state->shotMode = mode;
    state->shotCount = count;
}

unsigned long variableCameraStateFlags(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->stateFlags;
}

float variableCameraDistanceAt(unsigned int camera, unsigned int index) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->distance[index];
}

float variableCameraDistance(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->distance[0];
}

unsigned long variableCameraMatrixPtr(unsigned int camera) {
    return (int)reinterpret_cast<const VariableCameraBaseState *>(camera)->matrix;
}

float variableCameraLookZAt(unsigned int camera, unsigned int index) {
    return reinterpret_cast<const VariableCameraBaseState *>(index * sizeof(ShotVector) + camera)->look[0].z;
}

float variableCameraLookYAt(unsigned int camera, unsigned int index) {
    return reinterpret_cast<const VariableCameraBaseState *>(index * sizeof(ShotVector) + camera)->look[0].y;
}

float variableCameraLookXAt(unsigned int camera, unsigned int index) {
    return reinterpret_cast<const VariableCameraBaseState *>(index * sizeof(ShotVector) + camera)->look[0].x;
}

float variableCameraLookZ(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->look[0].z;
}

float variableCameraLookY(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->look[0].y;
}

float variableCameraLookX(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->look[0].x;
}

float variableCameraPosZAt(unsigned int camera, unsigned int index) {
    return reinterpret_cast<const VariableCameraBaseState *>(index * sizeof(ShotVector) + camera)->position[0].z;
}

float variableCameraPosYAt(unsigned int camera, unsigned int index) {
    return reinterpret_cast<const VariableCameraBaseState *>(index * sizeof(ShotVector) + camera)->position[0].y;
}

float variableCameraPosXAt(unsigned int camera, unsigned int index) {
    return reinterpret_cast<const VariableCameraBaseState *>(index * sizeof(ShotVector) + camera)->position[0].x;
}

float readVariableCameraPosZ(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->position[0].z;
}

float readVariableCameraPosY(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->position[0].y;
}

float readVariableCameraPosX(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->position[0].x;
}

float variableCameraFovScaleAt(unsigned int camera, unsigned int index) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->scale[index];
}

void setCameraFloatField128(unsigned int camera, float scale) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->scale[0] = scale;
}

unsigned long variableCameraUpdated(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->updated;
}

void setCameraWordField216(unsigned int camera, unsigned int updated) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->updated = updated;
}

void setVariableCameraFlags(unsigned int camera, unsigned int flags) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->flags = flags;
}

unsigned long variableCameraSubType(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->subtype;
}

unsigned long variableCameraType(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->type;
}

void setVariableCameraSubType(unsigned int camera, unsigned int subtype) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->subtype = subtype;
}

extern "C" void setVariableCameraTypePair(void *camera, int val) {
    VariableCameraBaseState *state = (VariableCameraBaseState *)camera;
    state->type = val;
    state->subtype = val;
}

void setVariableCameraDistance(unsigned int camera, float distance) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->distance[0] = distance;
}

void setCameraFloatField152(unsigned int camera, float z) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->position[0].z = z;
}

void setCameraFloatField148(unsigned int camera, float y) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->position[0].y = y;
}

void setVariableCameraPosX(unsigned int camera, float x) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->position[0].x = x;
}

void setCameraFloatField184(unsigned int camera, float z) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->look[0].z = z;
}

void setCameraFloatField180(unsigned int camera, float y) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->look[0].y = y;
}

void setVariableCameraLookX(unsigned int camera, float x) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->look[0].x = x;
}

void setCameraFloatField136(unsigned int camera, float zoom) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->zoom[0] = zoom;
}

float variableCameraZoomAt(unsigned int camera, unsigned int index) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->zoom[index];
}

unsigned int incrementVariableCameraFrameCounter(unsigned int camera) {
    VariableCameraBaseState *state = reinterpret_cast<VariableCameraBaseState *>(camera);
    int next = state->frameCounter + 1;
    state->frameCounter = next;
    return (unsigned long)next;
}

unsigned int incrementVariableCameraActiveCounter(unsigned int camera) {
    VariableCameraBaseState *state = reinterpret_cast<VariableCameraBaseState *>(camera);
    int next = state->active + 1;
    state->active = next;
    return (unsigned long)next;
}

unsigned long variableCameraFrameCounter(unsigned int camera) {
    return (int)reinterpret_cast<const VariableCameraBaseState *>(camera)->frameCounter;
}

unsigned long variableCameraActiveCounter(unsigned int camera) {
    return reinterpret_cast<const VariableCameraBaseState *>(camera)->active;
}

void setCameraWordField224(unsigned int camera, unsigned int frameCounter) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->frameCounter = frameCounter;
}

void setVariableCameraActiveCounter(unsigned int camera, unsigned int active) {
    reinterpret_cast<VariableCameraBaseState *>(camera)->active = active;
}

__asm__(".comm __ti18VariableCameraBase,12,8\n"
        ".globl _GLOBAL_$F$variableCameraDispatch\n"
        "_GLOBAL_$F$variableCameraDispatch = _GLOBAL_$F$constructVariableCameraBase\n");

extern const VirtualSlot variableCameraDispatch[] = {
    VIRTUAL_SLOT(__tf18VariableCameraBase),
    VIRTUAL_SLOT(destroyVariableCameraBase),
    VIRTUAL_SLOT(raceCameraBaseNoop),
    VIRTUAL_SLOT(variableCameraMultiplyMatrix),
    VIRTUAL_SLOT(variableCameraPosX),
    VIRTUAL_SLOT(variableCameraPosY),
    VIRTUAL_SLOT(variableCameraPosZ),
    VIRTUAL_SLOT(cameraBaseBuildMatrixA),
    VIRTUAL_SLOT(cameraBaseBuildMatrixB),
    VIRTUAL_SLOT(__pure_virtual),
    VIRTUAL_SLOT(variableCameraDefaultMode__Fv),
    VIRTUAL_SLOT(variableCameraFlags__FUi),
    VIRTUAL_SLOT(applyVariableCameraFrustum),
    VIRTUAL_SLOT(variableCameraDefaultUpdate),
    VIRTUAL_SLOT(__pure_virtual),
    VIRTUAL_SLOT(__pure_virtual),
    VIRTUAL_SLOT(__pure_virtual),
    VIRTUAL_SLOT(__pure_virtual),
    VIRTUAL_SLOT(__pure_virtual),
    VIRTUAL_SLOT(__pure_virtual),
    VIRTUAL_SLOT(raceCameraBaseStubZeroA__Fv),
    VIRTUAL_SLOT(__pure_virtual),
    VIRTUAL_SLOT(__pure_virtual),
    VIRTUAL_SLOT(raceCameraBaseStubZeroB__Fv),
};

extern "C" {
void *__tf10CameraBase(void);
extern int __ti10CameraBase[2];
extern int __ti18VariableCameraBase[3];

void *__tf18VariableCameraBase(void) {
    if (!__ti18VariableCameraBase[0]) {
        __tf10CameraBase();
        __rtti_si(__ti18VariableCameraBase, "18VariableCameraBase", __ti10CameraBase);
    }
    return __ti18VariableCameraBase;
}
}

