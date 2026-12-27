#ifndef CORE_CAMERA_ZOOM_PROJECTION_H
#define CORE_CAMERA_ZOOM_PROJECTION_H

struct ZoomProjection {
    unsigned char header[64];
    float matrix[16];
    float scale, pad84, zoom;
};

long shotRandomSeed(void);
extern "C" float raceTangent(float radians);

#endif
