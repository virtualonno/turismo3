#include "core/menu/arcade_control.h"
#include "core/menu/menu_entry.h"
#include "core/menu/smart_index_double_range.h"

namespace gt2k_menu {

// The ar/top page opens on the current mode.
int topEntry(const ArcadeControl *page) {
    return page->mode;
}

// The ar/connect page always opens on the same entry.
int connectEntry(const ArcadeControl *) {
    return 1;
}

extern const int arcadePageFactoryCount = 2;

MenuEntry_8 arcadePageFactories[2] = {
    MenuEntry_8("ar/connect", (void *)connectEntry),
    MenuEntry_8("ar/top", (void *)topEntry),
};

} // namespace gt2k_menu
