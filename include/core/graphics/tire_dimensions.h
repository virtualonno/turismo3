#ifndef CORE_GRAPHICS_TIRE_DIMENSIONS_H
#define CORE_GRAPHICS_TIRE_DIMENSIONS_H

struct TireDimensions {
    int wheel;
    float aspectRatio;
    float width;         // extent along the axle
    float outerRadius;   // outside of the rim, used to normalize the strips
    float treadRadius;
    float treadWidth;    // diameter of the bounding sphere
    float boundRadius;
    float corners[8][3];

    void set(float width, float radius, float ratio);
    void setOuterRadius(float width, float outer, float ratio);
    void setProfile(float width, float outer, float height);
};

#endif
