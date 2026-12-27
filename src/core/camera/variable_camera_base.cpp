#include <new>
#include "ee_hw.h"
#include "core/camera/shot_bank.h"
#include "core/camera/variable_camera_base.h"
#include "core/camera/zoom_projection.h"
#include "core/camera/zoom_projection_types.h"
#include "core/graphics/pgl_matrix.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/virtual_slot.h"
#include "gt3/compiler.h"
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
extern "C" void pglLoadMatrix(const float *matrix);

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

ee_u64 variableCameraDefaultMode(void) {
    return 3;
}

ee_u64 variableCameraFlags(unsigned int param_0) {
    return (short)*(unsigned short *)(unsigned char *)(param_0 + 6);
}

#ifndef EE_UINT128_TYPEDEF
#define EE_UINT128_TYPEDEF
typedef unsigned int uint128_t __attribute__((mode(TI)));
#endif

extern "C" void applyVariableCameraFrustum(void *camera, const float *frustum) {
    setCameraFrustum(frustum[0], frustum[1], frustum[3], frustum[2], frustum[4], frustum[5], frustum[6]);
    applyCameraMipmapLod(reinterpret_cast<ZoomProjection *>(camera), 1.428148f);
}

void applyVariableCameraMatrix(unsigned int param_0, ee_u64 param_1, uint128_t param_2) {
    pglMultiplyMatrix((const float *)(param_0 + 64));
    return;
}

namespace pdistd { float logf(float x); }
extern "C" void pglTexParameter(int parameter, int value);

extern "C" void applyCameraMipmapLod(ZoomProjection *camera, float zoom) {
    float val = (-pdistd::logf(zoom)) * 1.442695f + (-0.69314718f);
    pglTexParameter(10, (int)(val * 256.0f));
}

unsigned long raceCameraBaseStubZeroB ( void ) { return 0 ; }

unsigned long raceCameraBaseStubZeroA ( void ) { return 0 ; }

float variableCameraBlendWeight(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->blendWeight;
}

void setVariableCameraBlendWeight(unsigned int param_0, float param_1) {
    ((VariableCameraBaseState *)param_0)->blendWeight = param_1;
    return;
}

ee_u64 variableCameraTimerTwo(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->timerTwo;
}

void setVariableCameraTimerTwo(unsigned int param_0, unsigned int param_1) {
    ((VariableCameraBaseState *)param_0)->timerTwo = param_1;
    return;
}

ee_u64 variableCameraShotCount(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->shotCount;
}

ee_u64 variableCameraShotMode(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->shotMode;
}

extern "C" void setVariableCameraShotMode(void *camera, int mode, int count) {
    VariableCameraBaseState *state = (VariableCameraBaseState *)camera;
    state->shotMode = mode;
    state->shotCount = count;
}

ee_u64 variableCameraStateFlags(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->stateFlags;
}

float variableCameraDistanceAt(unsigned int param_0, unsigned int param_1) {
    return ((const VariableCameraBaseState *)param_0)->distance[param_1];
}

float variableCameraDistance(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->distance[0];
}

ee_u64 variableCameraMatrixPtr(unsigned int param_0) {
    return (int)(param_0 + 64);
}

float variableCameraLookZAt(unsigned int param_0, unsigned int param_1) {
    return *(float *)(unsigned char *)((param_1 << 4) + param_0 + 184);
}

float variableCameraLookYAt(unsigned int param_0, unsigned int param_1) {
    return *(float *)(unsigned char *)((param_1 << 4) + param_0 + 180);
}

float variableCameraLookXAt(unsigned int param_0, unsigned int param_1) {
    return *(float *)(unsigned char *)((param_1 << 4) + param_0 + 176);
}

float variableCameraLookZ(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->look[0].z;
}

float variableCameraLookY(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->look[0].y;
}

float variableCameraLookX(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->look[0].x;
}

float variableCameraPosZAt(unsigned int param_0, unsigned int param_1) {
    return *(float *)(unsigned char *)((param_1 << 4) + param_0 + 152);
}

float variableCameraPosYAt(unsigned int param_0, unsigned int param_1) {
    return *(float *)(unsigned char *)((param_1 << 4) + param_0 + 148);
}

float variableCameraPosXAt(unsigned int param_0, unsigned int param_1) {
    return *(float *)(unsigned char *)((param_1 << 4) + param_0 + 144);
}

float readVariableCameraPosZ(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->position[0].z;
}

float readVariableCameraPosY(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->position[0].y;
}

float readVariableCameraPosX(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->position[0].x;
}

float variableCameraFovScaleAt(unsigned int param_0, unsigned int param_1) {
    return ((const VariableCameraBaseState *)param_0)->scale[param_1];
}

void setCameraFloatField128 ( unsigned int param_0 , float param_1 ) { ((VariableCameraBaseState *)param_0)->scale[0] = param_1 ; return ; }

ee_u64 variableCameraUpdated(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->updated;
}

void setCameraWordField216 ( unsigned int param_0 , unsigned int param_1 ) { * ( unsigned int * ) ( unsigned char * ) ( ( unsigned int ) param_0 + 216 ) = param_1 ; return ; }

void setVariableCameraFlags(unsigned int param_0, unsigned int param_1) {
    ((VariableCameraBaseState *)param_0)->flags = param_1;
    return;
}

ee_u64 variableCameraSubType(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->subtype;
}

ee_u64 variableCameraType(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->type;
}

void setVariableCameraSubType(unsigned int param_0, unsigned int param_1) {
    ((VariableCameraBaseState *)param_0)->subtype = param_1;
    return;
}

extern "C" void setVariableCameraTypePair(void *camera, int val) {
    VariableCameraBaseState *state = (VariableCameraBaseState *)camera;
    state->type = val;
    state->subtype = val;
}

void setVariableCameraDistance(unsigned int param_0, float param_1) {
    *(float *)(unsigned char *)(param_0 + 208) = param_1;
    return;
}

void setCameraFloatField152 ( unsigned int param_0 , float param_1 ) { ((VariableCameraBaseState *)param_0)->position[0].z = param_1 ; return ; }

void setCameraFloatField148 ( unsigned int param_0 , float param_1 ) { ((VariableCameraBaseState *)param_0)->position[0].y = param_1 ; return ; }

void setVariableCameraPosX(unsigned int param_0, float param_1) {
    ((VariableCameraBaseState *)param_0)->position[0].x = param_1;
    return;
}

void setCameraFloatField184 ( unsigned int param_0 , float param_1 ) { ((VariableCameraBaseState *)param_0)->look[0].z = param_1 ; return ; }

void setCameraFloatField180 ( unsigned int param_0 , float param_1 ) { ((VariableCameraBaseState *)param_0)->look[0].y = param_1 ; return ; }

void setVariableCameraLookX(unsigned int param_0, float param_1) {
    ((VariableCameraBaseState *)param_0)->look[0].x = param_1;
    return;
}

void setCameraFloatField136 ( unsigned int param_0 , float param_1 ) { ((VariableCameraBaseState *)param_0)->zoom[0] = param_1 ; return ; }

float variableCameraZoomAt(unsigned int param_0, unsigned int param_1) {
    return ((const VariableCameraBaseState *)param_0)->zoom[param_1];
}

unsigned int incrementVariableCameraFrameCounter(unsigned int param_0) {
    unsigned int val_1;
    int val_2;

    val_1 = param_0 + 224;
    val_2 = *(unsigned int *)(unsigned char *)val_1 + 1;
    *(unsigned int *)(unsigned char *)val_1 = val_2;
    return (ee_u64)val_2;
}

unsigned int incrementVariableCameraActiveCounter(unsigned int param_0) {
    unsigned int val_1;
    int val_2;

    val_1 = param_0 + 220;
    val_2 = *(unsigned int *)(unsigned char *)val_1 + 1;
    *(unsigned int *)(unsigned char *)val_1 = val_2;
    return (ee_u64)val_2;
}

ee_u64 variableCameraFrameCounter(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 224);
}

ee_u64 variableCameraActiveCounter(unsigned int param_0) {
    return ((const VariableCameraBaseState *)param_0)->active;
}

void setCameraWordField224 ( unsigned int param_0 , unsigned int param_1 ) { * ( unsigned int * ) ( void * ) ( ( unsigned int ) param_0 + 224 ) = param_1 ; return ; }

void setVariableCameraActiveCounter(unsigned int param_0, unsigned int param_1) {
    ((VariableCameraBaseState *)param_0)->active = param_1;
    return;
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

