#ifndef GT3_CORE_MENU_SCENE_SURFACES_H
#define GT3_CORE_MENU_SCENE_SURFACES_H

#include "core/graphics/surface.h"

/* The two surfaces a menu scene is drawn through, with its light and its place on screen. */
struct SceneSurfaceView {
    int setup;
    int camera;
    int depth;
    int firstSurfaceEnabled;
    int secondSurfaceEnabled;
    Surface surfaceA;
    Surface surfaceB;
    float lightX;
    float lightY;
    float lightZ;
    float ambient;
    float centerX;
    float centerY;
    float width;
    float height;

    void setLight(float r, float g, float b) {
        lightX = r;
        lightY = g;
        lightZ = b;
    }

    SceneSurfaceView(int setup, int camera);
    void setDepth(int value) { depth = value; }
};

#endif
