#ifndef GT3_CORE_GARAGE_GARAGE_WHEEL_LIST_H
#define GT3_CORE_GARAGE_GARAGE_WHEEL_LIST_H

#include "core/menu/plist.h"

struct GarageWheel : gt2k_menu::Cell<GarageWheel> {
    virtual ~GarageWheel() {}
};

struct GarageWheelList : gt2k_menu::List<GarageWheel> {
    virtual ~GarageWheelList() {}
};

#endif
