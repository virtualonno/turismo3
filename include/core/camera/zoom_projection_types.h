#ifndef GT3_CORE_CAMERA_ZOOM_PROJECTION_TYPES_H
#define GT3_CORE_CAMERA_ZOOM_PROJECTION_TYPES_H

#include "core/camera/zoom_projection.h"

extern "C" {

void setCameraFrustum(float, float, float, float, float, float, float);
void applyCameraMipmapLod(ZoomProjection *, float);

static inline void applyZoom(ZoomProjection *camera, const float *p) {
    float zoom = camera->zoom;
    setCameraFrustum(p[0], p[1], p[3], p[2], p[4], p[5], p[6] * zoom);
    applyCameraMipmapLod(camera, camera->zoom);
}

}

#endif
