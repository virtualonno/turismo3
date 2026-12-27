#ifndef CORE_CAMERA_VIEW_VOLUME_H
#define CORE_CAMERA_VIEW_VOLUME_H

struct CameraDirection {
    float x, y, z;
    float dot(const CameraDirection &other) const;
};

// The offset is negative on the inner side of the plane.
struct ViewPlane {
    float x, y, z, offset;
};

struct ViewVolume {
    ViewPlane planes[6];

    int contains(const float *point);
};

#endif
