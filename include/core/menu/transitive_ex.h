#ifndef GT3_CORE_MENU_TRANSITIVE_EX_H
#define GT3_CORE_MENU_TRANSITIVE_EX_H

#include "core/menu/object.h"

class ShowRoomCar;

namespace gt2k_menu {

class TransitiveEX : public Transitive {
public:
    ShowRoomCar *car;
    TransitiveEX(ShowRoomCar *preview) : car(preview) {}
};

} // namespace gt2k_menu

#endif
