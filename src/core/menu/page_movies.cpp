#include "core/menu/page_movies.h"
#include "core/system/video_mode.h"

namespace gt2k_menu {

MenuEntry_24 modeMovie[PageMovieCount] = {
    MenuEntry_24("stream/arcade_menu_full.pss", (void *)640, VideoHeight, 1),
    MenuEntry_24("stream/level_menu_full.pss", (void *)640, VideoHeight, 1),
    MenuEntry_24("stream/laguna_full.pss", (void *)640, VideoHeight, 1),
    MenuEntry_24("stream/menu_bg2.pss", (void *)320, 112),
    MenuEntry_24("stream/laguna_full.pss", (void *)640, VideoHeight, 1),
    MenuEntry_24("stream/menu_bg.pss", (void *)640, VideoHeight / 2),
    MenuEntry_24("stream/arcade_top.pss", (void *)320, VideoHeight),
    MenuEntry_24("stream/arcade_level.pss", (void *)320, VideoHeight),
};

} // namespace gt2k_menu
