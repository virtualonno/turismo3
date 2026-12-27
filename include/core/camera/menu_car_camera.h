#ifndef CORE_CAMERA_MENU_CAR_CAMERA_H
#define CORE_CAMERA_MENU_CAR_CAMERA_H

#include "core/menu/menu_spring.h"
#include "core/system/pdistd_print_format.h"

struct CameraDispatch {
    char prefix[72];
    short adjustment;
    void (*attach)(void *, void *);
};

extern CameraDispatch cameraBaseDispatch, menuCameraDispatch;

struct CameraBase {
    CameraDispatch *dispatch;

    // A derived camera installs its own table before its members are built.
    CameraBase(CameraDispatch *derived) : dispatch(&cameraBaseDispatch) { dispatch = derived; }
    ~CameraBase();
#ifndef CORE_CAMERA_NO_PRINT_STATE
    void printState(const float *p) const {
        pdistd::printf("(%f, %f, %f) %f %f %f\n", p[3], p[4], p[5], p[6], p[7], p[8]);
    }
#endif
};

struct MenuCarCamera : CameraBase {
    int mode;
    gt2k_menu::MenuSpringVector eye;
    float eyeMotion[5];
    gt2k_menu::MenuSpringVector target;
    float targetMotion[5];
    gt2k_menu::MenuSpringVector up;
    float upMotion[2];
    gt2k_menu::MenuSpringPair angles;
    float angleMotion[3];
    gt2k_menu::MenuSpring distance;
    float distanceMotion[3];
    gt2k_menu::MenuSpringPair offset;
    float offsetMotion[4];
    gt2k_menu::MenuSpringPair rotation;
    float rotationMotion[4];
    float projection[7];

    MenuCarCamera() : CameraBase(&menuCameraDispatch), mode(0) {}
    int getMode() const { return mode; }
    void setMode(int value) { mode = value; }
    void setEye(float a, float b, float c);
    void setEye(const float *values);
    void setEyeMotion(float a, float b, float c, float d, float e);
    void setEyeMotion(const float *values);
    void setTarget(float a, float b, float c);
    void setTarget(const float *values);
    void setTargetMotion(float a, float b, float c, float d, float e);
    void setTargetMotion(const float *values);
    void setUp(float a, float b, float c);
    void setUp(const float *values);
    void setUpMotion(float a, float b);
    void setUpMotion(const float *values);
    void setOrbit(float a, float b, float c);
    void setOrbit(const float *values);
    void setOrbitMotion(float a, float b, float c, float d, float e, float f);
    void setOrbitMotion(const float *values);
    void setOffset(float a, float b);
    void setOffset(const float *values);
    void setOffsetMotion(float a, float b, float c, float d);
    void setOffsetMotion(const float *values);
    void setRotation(float a, float b);
    void setRotation(const float *values);
    void setRotationMotion(float a, float b, float c, float d);
    void setRotationMotion(const float *values);
    void loadView();
    void loadMirroredView();
    void setProjection(float a, float b, float c, float d, float e, float f, float g);
    void clearMotion();
    void updateEye();
    void updateOrbit();
    void setup();
};

#endif
