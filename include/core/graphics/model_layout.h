#ifndef CORE_GRAPHICS_MODEL_LAYOUT_H
#define CORE_GRAPHICS_MODEL_LAYOUT_H

#include "core/graphics/wheel_layout.h"

struct CarLightEntry;

struct ModelSection {
    int count;
    char *data;
};

// The tire files of a car by compound, eight for each mode.
struct ModelTires {
    int files[16];
};

/* What a car's model leaves to be drawn at run time: its tires, lamps and sparks. */
struct ModelLayout {
    unsigned magic, base;
    int header[3];
    struct Axle {
        int variant, tire; // the lettering on the sidewall
        float faceRadius, faceOffset, variantAngle;
    } axles[2];
    int defaultTire;
    int headCount;
    CarLightEntry *headLights;
    int tailCount;
    CarLightEntry *tailLights;
    int brakeCount;
    CarLightEntry *brakeLights;
    int sparkCount;
    float (*sparkPoints)[4];
    ModelSection sections[2];
    ModelTires *tires;
};

void relocateModelLayout(ModelLayout *layout);

struct ModelBlockOwner {
    ModelBlockOwner *base;
    ModelLayout *layout;
    ModelResource *model;
    WheelAsset *texture;
    WheelLayout *wheel;
    char *data;

    void fixup();
    void *alignedEnd() const;
};

#endif
