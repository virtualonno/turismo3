#include "core/camera/menu_car_camera.h"
#include "core/camera/showroom_camera.h"
#include "core/camera/zoom_projection.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/menu/menu_spring.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"

namespace pdistd { float fmodfWrap(float x, float y, bool positive); }
using gt2k_menu::MenuSpring;

extern char defaultControl[];

extern "C" {
void pglLookAt(float eyeX, float eyeY, float eyeZ, float centerX, float centerY, float centerZ,
               float upX, float upY, float upZ);
void destroyCameraBase(void *, int) __asm__("_$_10CameraBase");
void *__tf10CameraBase(void);
extern int __ti10CameraBase[2];
}

static inline void trackTarget(MenuSpring &axis, float target, float rate, float damping) {
    axis.force += (target - axis.position) * rate;
    axis.step(damping);
}

static inline void advanceAngle(MenuSpring &axis, float speed, float damping) {
    axis.force += speed;
    axis.step(damping);
    axis.position -= 0.0f;
    axis.position = pdistd::fmodfWrap(axis.position, 360.0f, true) + 0.0f;
}

static inline void mirrorPosition(gt2k_menu::MenuSpring &spring) {
    spring.position = -spring.position;
}

static inline void mirrorAngle(gt2k_menu::MenuSpring &spring) {
    spring.position = 360.0 - spring.position;
}

void MenuCarCamera::clearMotion() {
    eye.x.setPosition(0.0f);
    eye.y.setPosition(0.0f);
    eye.z.setPosition(0.0f);
    eyeMotion[0] = 0.0f;
    eyeMotion[1] = 0.0f;
    eyeMotion[2] = 0.0f;
    eyeMotion[3] = 0.0f;
    eyeMotion[4] = 0.0f;
    target.x.setPosition(0.0f);
    target.y.setPosition(0.0f);
    target.z.setPosition(0.0f);
    targetMotion[0] = 0.0f;
    targetMotion[1] = 0.0f;
    targetMotion[2] = 0.0f;
    targetMotion[3] = 0.0f;
    targetMotion[4] = 0.0f;
    up.x.setPosition(0.0f);
    up.y.setPosition(0.0f);
    up.z.setPosition(0.0f);
    upMotion[0] = 0.0f;
    upMotion[1] = 0.0f;
    angles.x.setPosition(0.0f);
    angles.y.setPosition(0.0f);
    angleMotion[0] = 0.0f;
    angleMotion[1] = 0.0f;
    angleMotion[2] = 0.0f;
    distance.setPosition(0.0f);
    distanceMotion[0] = 0.0f;
    distanceMotion[1] = 0.0f;
    distanceMotion[2] = 0.0f;
    offset.x.setPosition(0.0f);
    offset.y.setPosition(0.0f);
    offsetMotion[0] = 0.0f;
    offsetMotion[1] = 0.0f;
    offsetMotion[2] = 0.0f;
    offsetMotion[3] = 0.0f;
    rotation.x.setPosition(0.0f);
    rotation.y.setPosition(0.0f);
    rotationMotion[0] = 0.0f;
    rotationMotion[1] = 0.0f;
    rotationMotion[2] = 0.0f;
    rotationMotion[3] = 0.0f;
}

void MenuCarCamera::setEye(float a, float b, float c) {
    eye.x.setPosition(a);
    eye.y.setPosition(b);
    eye.z.setPosition(c);
}

void MenuCarCamera::setEye(const float *values) {
    eye.x.setPosition(values[0]);
    eye.y.setPosition(values[1]);
    eye.z.setPosition(values[2]);
}

void MenuCarCamera::setEyeMotion(float a, float b, float c, float d, float e) {
    eyeMotion[0] = a;
    eyeMotion[1] = b;
    eyeMotion[2] = c;
    eyeMotion[3] = d;
    eyeMotion[4] = e;
}

void MenuCarCamera::setEyeMotion(const float *values) {
    eyeMotion[0] = values[0];
    eyeMotion[1] = values[1];
    eyeMotion[2] = values[2];
    eyeMotion[3] = values[3];
    eyeMotion[4] = values[4];
}

void MenuCarCamera::setTarget(float a, float b, float c) {
    target.x.setPosition(a);
    target.y.setPosition(b);
    target.z.setPosition(c);
}

void MenuCarCamera::setTarget(const float *values) {
    target.x.setPosition(values[0]);
    target.y.setPosition(values[1]);
    target.z.setPosition(values[2]);
}

void MenuCarCamera::setTargetMotion(float a, float b, float c, float d, float e) {
    targetMotion[0] = a;
    targetMotion[1] = b;
    targetMotion[2] = c;
    targetMotion[3] = d;
    targetMotion[4] = e;
}

void MenuCarCamera::setTargetMotion(const float *values) {
    targetMotion[0] = values[0];
    targetMotion[1] = values[1];
    targetMotion[2] = values[2];
    targetMotion[3] = values[3];
    targetMotion[4] = values[4];
}

void MenuCarCamera::setUp(float a, float b, float c) {
    up.x.setPosition(a);
    up.y.setPosition(b);
    up.z.setPosition(c);
}

void MenuCarCamera::setUp(const float *values) {
    up.x.setPosition(values[0]);
    up.y.setPosition(values[1]);
    up.z.setPosition(values[2]);
}

void MenuCarCamera::setUpMotion(float a, float b) {
    upMotion[0] = a;
    upMotion[1] = b;
}

void MenuCarCamera::setUpMotion(const float *values) {
    upMotion[0] = values[0];
    upMotion[1] = values[1];
}

void MenuCarCamera::setOrbit(float a, float b, float c) {
    angles.x.setPosition(a);
    angles.y.setPosition(b);
    distance.setPosition(c);
}

void MenuCarCamera::setOrbit(const float *values) {
    angles.x.setPosition(values[0]);
    angles.y.setPosition(values[1]);
    distance.setPosition(values[2]);
}

void MenuCarCamera::setOrbitMotion(float a, float b, float c, float d, float e, float f) {
    angleMotion[0] = a;
    angleMotion[1] = b;
    angleMotion[2] = c;
    distanceMotion[0] = d;
    distanceMotion[1] = e;
    distanceMotion[2] = f;
}

void MenuCarCamera::setOrbitMotion(const float *values) {
    angleMotion[0] = values[0];
    angleMotion[1] = values[1];
    angleMotion[2] = values[2];
    distanceMotion[0] = values[3];
    distanceMotion[1] = values[4];
    distanceMotion[2] = values[5];
}

void MenuCarCamera::setOffset(float a, float b) {
    offset.x.setPosition(a);
    offset.y.setPosition(b);
    offsetMotion[0] = a;
    offsetMotion[1] = b;
}

void MenuCarCamera::setOffset(const float *values) {
    offset.x.setPosition(values[0]);
    offset.y.setPosition(values[1]);
}

void MenuCarCamera::setOffsetMotion(float a, float b, float c, float d) {
    offsetMotion[0] = a;
    offsetMotion[1] = b;
    offsetMotion[2] = c;
    offsetMotion[3] = d;
}

void MenuCarCamera::setOffsetMotion(const float *values) {
    offsetMotion[0] = values[0];
    offsetMotion[1] = values[1];
    offsetMotion[2] = values[2];
    offsetMotion[3] = values[3];
}

void MenuCarCamera::setRotation(float a, float b) {
    rotation.x.setPosition(a);
    rotation.y.setPosition(b);
    rotationMotion[0] = a;
    rotationMotion[1] = b;
}

void MenuCarCamera::setRotation(const float *values) {
    rotation.x.setPosition(values[0]);
    rotation.y.setPosition(values[1]);
    rotationMotion[0] = values[2];
    rotationMotion[1] = values[3];
}

void MenuCarCamera::setRotationMotion(float a, float b, float c, float d) {
    rotationMotion[0] = a;
    rotationMotion[1] = b;
    rotationMotion[2] = c;
    rotationMotion[3] = d;
}

void MenuCarCamera::setRotationMotion(const float *values) {
    rotationMotion[0] = values[0];
    rotationMotion[1] = values[1];
    rotationMotion[2] = values[2];
    rotationMotion[3] = values[3];
}

void MenuCarCamera::loadView() {
    int index = showroomCameraIndex(this);
    setTarget(showroomCameraValues(showroomCameraTable(), 52, index));
    setTargetMotion(showroomCameraValues(showroomCameraTable(), 56, index));
    setOrbit(showroomCameraValues(showroomCameraTable(), 61, index));
    setOrbitMotion(showroomCameraValues(showroomCameraTable(), 65, index));
    setOffset(showroomCameraValues(showroomCameraTable(), 71, index));
    setRotation(showroomCameraValues(showroomCameraTable(), 71, index) + 2);
    float fov = showroomCameraValue(showroomCameraTable(), 75, index);
    float scale = raceTangent(fov * 0.5f / 180.0f * 3.1415927f);
    setProjection(-320.0f, 320.0f, -224.0f, 224.0f, 0.1f, 1000.0f, 320.0f / scale);
}

void MenuCarCamera::loadMirroredView() {
    int index = showroomCameraIndex(this);
    setTarget(showroomCameraValues(showroomCameraTable(), 52, index));
    mirrorPosition(target.x);
    setTargetMotion(showroomCameraValues(showroomCameraTable(), 56, index));
    targetMotion[0] = -targetMotion[0];
    setOrbit(showroomCameraValues(showroomCameraTable(), 61, index));
    mirrorAngle(angles.y);
    setOrbitMotion(showroomCameraValues(showroomCameraTable(), 65, index));
    angleMotion[1] = -angleMotion[1];
    setOffset(showroomCameraValues(showroomCameraTable(), 71, index));
    mirrorPosition(offset.x);
    offsetMotion[0] = -offsetMotion[0];
    setRotation(showroomCameraValues(showroomCameraTable(), 71, index) + 2);
    mirrorPosition(rotation.y);
    rotationMotion[1] = -rotationMotion[1];
    float fov = showroomCameraValue(showroomCameraTable(), 75, index);
    float scale = raceTangent(fov * 0.5f / 180.0f * 3.1415927f);
    setProjection(-320.0f, 320.0f, -224.0f, 224.0f, 0.1f, 1000.0f, 320.0f / scale);
}

void MenuCarCamera::setup() {
    clearMotion();
    if (mode == 2) loadMirroredView();
    else loadView();
    dispatch->attach((char *)this + dispatch->adjustment, defaultControl);
}

void MenuCarCamera::setProjection(float a, float b, float c, float d, float e, float f, float g) {
    projection[0] = a;
    projection[1] = b;
    projection[2] = c;
    projection[3] = d;
    projection[4] = e;
    projection[5] = f;
    projection[6] = g;
}

extern "C" {
float menuCameraEye[4] __attribute__((section(".bss"), aligned(16))) = { 0.0f };
float menuCameraOrbit[4] __attribute__((section(".bss"), aligned(16))) = { 0.0f };

void applyMenuCarProjection(MenuCarCamera *camera) {
    setCameraFrustum(camera->projection[0], camera->projection[1], camera->projection[2], camera->projection[3],
                     camera->projection[4], camera->projection[5], camera->projection[6]);
}

void transformMenuCarCamera(MenuCarCamera *camera, float scale) {
    pglMatrixMode(0);
    pglPushMatrix();
    pglLoadIdentity();
    menuCameraOrbit[0] = 0.0f;
    menuCameraOrbit[1] = 0.0f;
    menuCameraOrbit[2] = camera->distance.position;
    menuCameraOrbit[3] = 1.0f;
    scaleModel(scale, 1.0f, 1.0f);
    gt2k_menu::setCameraParamFloat(camera->angles.y.position);
    pglRotateX(camera->angles.x.position);
    projectParticle(menuCameraEye, menuCameraOrbit);
    pglPopMatrix();
    translateModel(camera->offset.x.position, camera->offset.y.position, 0.0f);
    gt2k_menu::setCameraParamFloat(camera->rotation.y.position);
    pglRotateX(camera->rotation.x.position);
    pglLookAt(menuCameraEye[0], menuCameraEye[1], menuCameraEye[2], camera->target.x.getPosition(),
              camera->target.y.getPosition(), camera->target.z.getPosition(), 0.0f, 1.0f, 0.0f);
    camera->eye.x.setPosition(menuCameraEye[0]);
    camera->eye.y.setPosition(menuCameraEye[1]);
    camera->eye.z.setPosition(menuCameraEye[2]);
}

void applyMenuCarTransform(MenuCarCamera *camera) {
    transformMenuCarCamera(camera, 1.0f);
}
}

void MenuCarCamera::updateOrbit() {
    trackTarget(target.x, targetMotion[0], targetMotion[3], targetMotion[4]);
    trackTarget(target.y, targetMotion[1], targetMotion[3], targetMotion[4]);
    trackTarget(target.z, targetMotion[2], targetMotion[3], targetMotion[4]);
    trackTarget(distance, distanceMotion[0], distanceMotion[1], distanceMotion[2]);
    advanceAngle(angles.x, angleMotion[0], angleMotion[2]);
    advanceAngle(angles.y, angleMotion[1], angleMotion[2]);
    trackTarget(offset.x, offsetMotion[0], offsetMotion[2], offsetMotion[3]);
    trackTarget(offset.y, offsetMotion[1], offsetMotion[2], offsetMotion[3]);
    trackTarget(rotation.x, rotationMotion[0], rotationMotion[2], rotationMotion[3]);
    trackTarget(rotation.y, rotationMotion[1], rotationMotion[2], rotationMotion[3]);
}

unsigned long menuCarCameraTargetPtr(unsigned int camera) {
    return (int)&reinterpret_cast<MenuCarCamera *>(camera)->angles.y;
}

float menuCarCameraTargetZ(unsigned int camera) {
    return reinterpret_cast<const MenuCarCamera *>(camera)->angles.y.position;
}

unsigned long menuCarCameraMode(unsigned int camera) {
    return reinterpret_cast<const MenuCarCamera *>(camera)->mode;
}

void setMenuCarCameraMode(unsigned int camera, unsigned int mode) {
    reinterpret_cast<MenuCarCamera *>(camera)->mode = mode;
}

MenuCarCamera *initializeMenuCamera(MenuCarCamera *camera) {
    camera->dispatch = &menuCameraDispatch;
    camera->mode = 0;
    camera->eye.x.setPosition(0.0f);
    camera->eye.y.setPosition(0.0f);
    camera->eye.z.setPosition(0.0f);
    camera->target.x.setPosition(0.0f);
    camera->target.y.setPosition(0.0f);
    camera->target.z.setPosition(0.0f);
    camera->up.x.setPosition(0.0f);
    camera->up.y.setPosition(0.0f);
    camera->up.z.setPosition(0.0f);
    camera->angles.x.setPosition(0.0f);
    camera->angles.y.setPosition(0.0f);
    camera->distance.setPosition(0.0f);
    camera->offset.x.setPosition(0.0f);
    camera->offset.y.setPosition(0.0f);
    camera->rotation.x.setPosition(0.0f);
    camera->rotation.y.setPosition(0.0f);
    return camera;
}

void MenuCarCamera::updateEye() {
    trackTarget(eye.x, eyeMotion[0], eyeMotion[3], eyeMotion[4]);
    trackTarget(eye.y, eyeMotion[1], eyeMotion[3], eyeMotion[4]);
    trackTarget(eye.z, eyeMotion[2], eyeMotion[3], eyeMotion[4]);
}

unsigned long cameraOffsetAddr88(unsigned int camera) {
    return (unsigned long)(long)(int)&reinterpret_cast<MenuCarCamera *>(camera)->target.z;
}

unsigned long menuCarCameraFocusPtr(unsigned int camera) {
    return (int)&reinterpret_cast<MenuCarCamera *>(camera)->target.y;
}

unsigned long menuCarCameraEyePtr(unsigned int camera) {
    return (int)&reinterpret_cast<MenuCarCamera *>(camera)->target.x;
}

float *cameraOffsetFloatPtr8(float *p) { return p + 8; }

float *cameraOffsetFloatPtr5(float *p) { return p + 5; }

float *cameraOffsetFloatPtr2(float *p) { return p + 2; }

__asm__(".comm __ti13MenuCarCamera,12,8");

extern "C" {
extern int __ti13MenuCarCamera[3];
void *__tf13MenuCarCamera(void);
void releaseMenuCarCamera(void *camera, int flags);
void slot___tf13MenuCarCamera() __asm__("__tf13MenuCarCamera");
void slot_releaseMenuCarCamera() __asm__("releaseMenuCarCamera");
void slot_applyMenuCarProjection() __asm__("applyMenuCarProjection");
void slot_applyMenuCarTransform() __asm__("applyMenuCarTransform");
void slot_cameraBaseDefaultX__Fv() __asm__("cameraBaseDefaultX__Fv");
void slot_cameraBaseDefaultY() __asm__("cameraBaseDefaultY");
void slot_cameraBaseDefaultZ() __asm__("cameraBaseDefaultZ");
void slot_cameraBaseStoreProjectionMatrix() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseStoreViewMatrix() __asm__("cameraBaseStoreViewMatrix");
void slot_updateOrbit__13MenuCarCamera() __asm__("updateOrbit__13MenuCarCamera");
}

extern const VirtualSlot menuCameraVtable[10] __asm__("menuCameraDispatch") __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tf13MenuCarCamera),
    VIRTUAL_SLOT(releaseMenuCarCamera),
    VIRTUAL_SLOT(applyMenuCarProjection),
    VIRTUAL_SLOT(applyMenuCarTransform),
    VIRTUAL_SLOT(cameraBaseDefaultX__Fv),
    VIRTUAL_SLOT(cameraBaseDefaultY),
    VIRTUAL_SLOT(cameraBaseDefaultZ),
    VIRTUAL_SLOT(cameraBaseStoreProjectionMatrix),
    VIRTUAL_SLOT(cameraBaseStoreViewMatrix),
    VIRTUAL_SLOT(updateOrbit__13MenuCarCamera),
};

extern "C" {
void *__tf13MenuCarCamera(void) {
    if (!__ti13MenuCarCamera[0]) {
        __tf10CameraBase();
        __rtti_si(__ti13MenuCarCamera, "13MenuCarCamera", __ti10CameraBase);
    }
    return __ti13MenuCarCamera;
}

void releaseMenuCarCamera(void *camera, int flags) {
    destroyCameraBase(camera, flags);
}
}
