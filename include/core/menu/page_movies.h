#ifndef GT3_CORE_MENU_PAGE_MOVIES_H
#define GT3_CORE_MENU_PAGE_MOVIES_H

#include "core/menu/menu_entry.h"

namespace gt2k_menu {

// The film behind each page of the arcade menu.
enum PageMovie {
    ModePageMovie,
    LevelPageMovie,
    ClassPageMovie,
    CarPageMovie,
    CoursePageMovie,
    TitlePageMovie,
    PageMovieCount = 8
};

extern MenuEntry_24 modeMovie[PageMovieCount];

} // namespace gt2k_menu

#endif
