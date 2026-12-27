#ifndef GT3_CORE_GARAGE_GARAGE_CAR_LIST_H
#define GT3_CORE_GARAGE_GARAGE_CAR_LIST_H

#ifdef GT3_GARAGE_CAR_LIST_ONLY
#include "core/menu/plist.h"
struct GarageCar;
#else
#include "core/garage/car_information.h"
#include "core/menu/plist.h"

#ifndef GT3_CORE_GARAGE_GARAGE_CAR_H
struct GarageCar : gt2k_menu::Cell<GarageCar>, CarInformation {
    int m_present, m_index;

    GarageCar();
};
#endif
#endif

struct GarageCarList : gt2k_menu::List<GarageCar> {
    virtual ~GarageCarList() {}
};

#endif
