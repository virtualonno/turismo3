#ifndef CORE_GRAPHICS_TIRE_MODEL_H
#define CORE_GRAPHICS_TIRE_MODEL_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/graphics/wheel_layout.h"
#include "core/graphics/tire_packet.h"

struct TireModelBase {
    TireOwner tire;
    int defaultVariant;

    TireModelBase();
    virtual ~TireModelBase();
    int testBounds();
    virtual int update();
    void show();
    int modelOffset() const;
    int variant() const;
};

#endif
