#ifndef GT3_CORE_GARAGE_GARAGE_CAR_H
#define GT3_CORE_GARAGE_GARAGE_CAR_H

#include "core/garage/car_information.h"
#include "core/menu/plist.h"

#if defined(__GNUG__) && !defined(GT3_EMIT_GARAGE_CAR_VTABLES)
#pragma interface
#endif

// A car on the garage list, or a copy of one that lives on the stack.
struct GarageCar : gt2k_menu::Cell<GarageCar>, CarInformation {
    int m_present, m_index;

    GarageCar();
};

namespace gt2k_menu {

// Keep the link destructor with GarageCar. EE GCC emits deferred inlines in
// reverse order, so controls that own a car must be defined after this point.
template<> inline Cell<GarageCar>::~Cell() {}

} // namespace gt2k_menu

#endif
