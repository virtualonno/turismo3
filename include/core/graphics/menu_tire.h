#ifndef CORE_GRAPHICS_MENU_TIRE_H
#define CORE_GRAPHICS_MENU_TIRE_H

#include "core/graphics/tire_model.h"

struct MenuTireModel : TireModelBase {
    TirePacket packet;
    ModelResource *wheelModel;

    MenuTireModel();
    virtual int update();
    virtual ~MenuTireModel();
};

// The menu drawing interface shares the model's packet and wheel resource.
struct MenuTireState {
    MenuTireModel base;
    TStripChunk *build(TStripChunk *buffer, int segments);
    void drawWheel(float toe, float camber, float spin, int drawTire, int drawProfile);
};

#endif
