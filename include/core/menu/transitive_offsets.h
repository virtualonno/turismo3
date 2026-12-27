#ifndef GT3_CORE_MENU_TRANSITIVE_OFFSETS_H
#define GT3_CORE_MENU_TRANSITIVE_OFFSETS_H

#include "core/menu/object.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

struct TransitiveWave4 : public Transitive {
    void getGlobalOffset(float *outX, float *outY) const;
    void getAccumPos(float *outX, float *outY) const;
};

} // namespace gt2k_menu

#endif
