#ifndef GT3_CORE_RACE_RACE_CAMERA_BASE_H
#define GT3_CORE_RACE_RACE_CAMERA_BASE_H

class CameraBase {
public:
    virtual ~CameraBase();
};

class RaceCameraBase : public CameraBase {
public:
    virtual ~RaceCameraBase() {}
};

#endif
