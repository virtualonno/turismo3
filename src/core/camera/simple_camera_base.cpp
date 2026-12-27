#include "core/camera/zoom_projection.h"
#include "core/graphics/pgl_matrix.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"

extern "C" void destroyCameraBase(void *, int) __asm__("_$_10CameraBase");

extern "C" {
void slot___tf16SimpleCameraBase() __asm__("__tf16SimpleCameraBase");
void slot_destroySimpleCameraBase() __asm__("destroySimpleCameraBase");
void slot_applySimpleCameraFrustum() __asm__("applySimpleCameraFrustum");
void slot_cameraEmptyHookTwo() __asm__("cameraEmptyHookTwo");
void slot_cameraBaseDefaultFloatA() __asm__("cameraBaseDefaultX__Fv");
void slot_cameraBaseDefaultFloatB() __asm__("cameraBaseDefaultY");
void slot_cameraBaseDefaultFloatC() __asm__("cameraBaseDefaultZ");
void slot_cameraBaseBuildMatrixA() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseBuildMatrixB() __asm__("cameraBaseStoreViewMatrix");
void slot_applySimpleCameraTileFrustum() __asm__("applySimpleCameraTileFrustum");
void slot_normalizeSimpleCameraAngles() __asm__("normalizeSimpleCameraAngles");
}

extern const VirtualSlot simpleCameraDispatch[];

struct SimpleCameraStorage {
    const VirtualSlot *dispatch;
    float viewportX;
    float viewportY;
    float eyeX;
    float eyeY;
    float eyeZ;
    float targetX;
    float targetY;
    float targetZ;
    float left;
    float right;
    float bottom;
    float top;
    float nearPlane;
    float farPlane;
    float distance;
};

extern "C" void setCameraFrustumBounds ( void * camera , float left , float right , float bottom , float top , float nearPlane , float farPlane , float distance ) { float * p = ( float * ) camera ; p [ 9 ] = left ; p [ 10 ] = right ; p [ 11 ] = bottom ; p [ 12 ] = top ; p [ 13 ] = nearPlane ; p [ 14 ] = farPlane ; p [ 15 ] = distance ; }

extern "C" void applySimpleCameraFrustum(void *camera) {
    float *p = (float *)camera;
    setCameraFrustum(p[9], p[10], p[11], p[12], p[13], p[14], p[15]);
}

extern "C" void applySimpleCameraTileFrustum(void *camera, int tile, int div) {
    if (tile == 0) {
        const VirtualSlot *vtable = *(const VirtualSlot **)camera;
        reinterpret_cast<void (*)(void *)>(vtable[2].function)(
            reinterpret_cast<char *>(camera) + vtable[2].adjust);
        return;
    }
    float *p = (float *)camera;
    int idx = tile - 1;
    int row = idx / div;
    int col = idx % div;
    float w = (p[10] - p[9]) / (float)div;
    float h = (p[12] - p[11]) / (float)div;
    setCameraFrustum(p[9] + w * (float)col,
                p[9] + w * (float)(col + 1),
                p[12] - h * (float)(row + 1),
                p[12] - h * (float)row,
                p[13], p[14], p[15]);
}

extern "C" void normalizeSimpleCameraAngles(void *camera) {
    float *angles = (float *)camera;

    while (angles[6] > 180.0f)
        angles[6] -= 360.0f;
    while (angles[6] < -180.0f)
        angles[6] += 360.0f;
    while (angles[7] > 180.0f)
        angles[7] -= 360.0f;
    while (angles[7] < -180.0f)
        angles[7] += 360.0f;
    while (angles[8] > 180.0f)
        angles[8] -= 360.0f;
    while (angles[8] < -180.0f)
        angles[8] += 360.0f;
}

extern "C" void printSimpleCameraState(void *camera) {
    const SimpleCameraStorage *c = (const SimpleCameraStorage *)camera;
    pdistd::printf("(%f, %f, %f) %f %f %f\n", c->eyeX, c->eyeY, c->eyeZ,
                   c->targetX, c->targetY, c->targetZ);
}

float simpleCameraFarPlane(unsigned int param_0) {
    return ((const SimpleCameraStorage *)param_0)->farPlane;
}

float simpleCameraNearPlane(unsigned int param_0) {
    return ((const SimpleCameraStorage *)param_0)->nearPlane;
}

float simpleCameraEyeZ(unsigned int param_0) {
    return ((const SimpleCameraStorage *)param_0)->eyeZ;
}

float simpleCameraEyeY(unsigned int param_0) {
    return ((const SimpleCameraStorage *)param_0)->eyeY;
}

float simpleCameraEyeX(unsigned int param_0) {
    return ((const SimpleCameraStorage *)param_0)->eyeX;
}

void setCameraNearFloat56 ( unsigned int param_0 , float param_1 ) { ((SimpleCameraStorage *)param_0)->farPlane = param_1; return ; }

void setCameraNearFloat52 ( unsigned int param_0 , float param_1 ) { ((SimpleCameraStorage *)param_0)->nearPlane = param_1; return ; }

extern "C" void setCameraFrustumBounds(void *, float, float, float, float, float, float, float);

extern "C" void setSimpleCameraFrustum(void *camera, float left, float right, float bottom,
                            float top, float nearPlane, float farPlane) {
    setCameraFrustumBounds(camera, left, right, bottom, top, nearPlane, farPlane, nearPlane);
}

extern "C" void setCameraViewportXY ( void * camera , float x , float y ) { SimpleCameraStorage * c = ( SimpleCameraStorage * ) camera ; c->viewportX = x ; c->viewportY = y ; }

extern "C" void setCameraTargetVec ( void * camera , float x , float y , float z ) { SimpleCameraStorage * c = ( SimpleCameraStorage * ) camera ; c->targetX = x ; c->targetY = y ; c->targetZ = z ; }

extern "C" void setCameraEyeVec ( void * camera , float x , float y , float z ) { SimpleCameraStorage * c = ( SimpleCameraStorage * ) camera ; c->eyeX = x ; c->eyeY = y ; c->eyeZ = z ; }


extern "C" void *constructSimpleCameraBase(void *camera) {
    struct SimpleCam {
        const VirtualSlot *vtable;
        float f[15];
    };
    SimpleCam *c = (SimpleCam *)camera;
    c->vtable = simpleCameraDispatch;
    c->f[0] = 0.0f;
    c->f[1] = 0.0f;
    c->f[2] = 0.0f;
    c->f[3] = 0.0f;
    c->f[4] = 0.0f;
    c->f[5] = 0.0f;
    c->f[6] = 0.0f;
    c->f[7] = 0.0f;
    c->f[8] = 0.0f;
    c->f[9] = 0.0f;
    c->f[10] = 0.0f;
    c->f[11] = 0.0f;
    c->f[12] = 0.0f;
    c->f[13] = 0.0f;
    c->f[14] = 0.0f;
    return c;
}

__asm__(".comm __ti16SimpleCameraBase,12,8\n"
        ".globl _GLOBAL_$F$simpleCameraDispatch\n"
        "_GLOBAL_$F$simpleCameraDispatch = _GLOBAL_$F$setCameraFrustumBounds\n");

extern const VirtualSlot simpleCameraDispatch[] = {
    VIRTUAL_SLOT(__tf16SimpleCameraBase),
    VIRTUAL_SLOT(destroySimpleCameraBase),
    VIRTUAL_SLOT(applySimpleCameraFrustum),
    VIRTUAL_SLOT(cameraEmptyHookTwo),
    VIRTUAL_SLOT(cameraBaseDefaultFloatA),
    VIRTUAL_SLOT(cameraBaseDefaultFloatB),
    VIRTUAL_SLOT(cameraBaseDefaultFloatC),
    VIRTUAL_SLOT(cameraBaseBuildMatrixA),
    VIRTUAL_SLOT(cameraBaseBuildMatrixB),
    VIRTUAL_SLOT(applySimpleCameraTileFrustum),
    VIRTUAL_SLOT(normalizeSimpleCameraAngles),
};

extern "C" {
void *__tf10CameraBase(void);
extern int __ti10CameraBase[2];
extern int __ti16SimpleCameraBase[3];

void *__tf16SimpleCameraBase(void) {
    if (!__ti16SimpleCameraBase[0]) {
        __tf10CameraBase();
        __rtti_si(__ti16SimpleCameraBase, "16SimpleCameraBase", __ti10CameraBase);
    }
    return __ti16SimpleCameraBase;
}
}

extern "C" void destroySimpleCameraBase(void *camera, int flags) {
    destroyCameraBase(camera, flags);
}

