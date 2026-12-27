#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/arcade_control.h"
#include "core/menu/control_base.h"
#include "core/menu/mpeg_surface.h"
#include "core/menu/page_movies.h"
#include "core/menu/scroll_loop.h"
#include "core/menu/records_navigation.h"
#include "core/system/video_mode.h"

extern "C" void playPageMovie(MpegSurface *, const void *);
void playMenuSe(int soundId);
namespace gt2k_menu {

extern MpegSurface g_mpegSurface;

struct AttractKeys {
    unsigned char control[0xe8];
    int confirm;
    int cancel;
};

struct AttractControl {
    unsigned char controlPrefix[0x26c];
    int idleFrames;
    bool idleExpired;

    void expire() { idleExpired = 1; }
    int expired() const { return idleExpired; }
    void onUpdate() { reinterpret_cast<ControlBase *>(this)->onUpdate(); }
};

int ArcadeControl::pushStart(int) {
    playPageMovie(&g_mpegSurface, &modeMovie[TitlePageMovie]);
    RecordsNavigation *page = reinterpret_cast<RecordsNavigation *>(prefix + 0x2e4);
    page->open("ar/push_start", 0);
    page->enter(0);
    ScrollLoopControl *scroll = reinterpret_cast<ScrollLoopControl *>(this);
    scroll->animateScrollTarget();
    AttractKeys *pad = reinterpret_cast<AttractKeys *>(this);
    AttractControl *control = reinterpret_cast<AttractControl *>(this);
    int result;
    for (;;) {
        if (pad->confirm) {
            playMenuSe(5);
            result = 1;
            break;
        } else {
            if (pad->cancel) control->expire();
            control->onUpdate();
            if (control->expired()) {
                result = 0;
                goto finish;
            }
        }
    }
finish:
    scroll->runScrollLoop();
    page->finish();
    return result;
}

} // namespace gt2k_menu

