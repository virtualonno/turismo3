#ifndef GT3_CORE_RACE_CAMERA_SETUP_H
#define GT3_CORE_RACE_CAMERA_SETUP_H

template <class Method>
struct CameraMethod {
    short adjustment, index;
    Method invoke;
};

#endif
