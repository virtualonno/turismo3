#include "core/menu/smart_index_double_range.h"
#include "core/menu/arcade_control.h"
#include "core/menu/control_base.h"
#include "core/menu/records_navigation.h"
#include "core/menu/scroll_loop.h"
#include "core/menu/smart_index.h"
#include "core/menu/mpeg_surface.h"
#include "core/menu/page_movies.h"
#include "core/system/link_protocol.h"

extern int portReadyCount;
pdi1394 *currentPortMap();
extern "C" void playPageMovie(MpegSurface *, const void *);

namespace gt2k_menu {

extern MpegSurface g_mpegSurface;

int exchangeRaceSelection(int car, int category, int color, int handling, int transmission, int *course);

struct LinkRaceInput {
    unsigned char pad0[624];
    bool m_idleExpired;
    unsigned char padBase[sizeof(ControlBase) - 624 - sizeof(bool)];
    char render[88];
    RecordsNavigation navigation;
    int expired() const { return m_idleExpired; }
    ControlBase *asControl() { return reinterpret_cast<ControlBase *>(this); }
};

int ArcadeControl::waitForRace(int) {
    SmartIndexT<int> *index = reinterpret_cast<SmartIndexT<int> *>(&course);
    int ready = 0;
    ScrollLoopControl *scroll = reinterpret_cast<ScrollLoopControl *>(this);
    LinkRaceInput *control = reinterpret_cast<LinkRaceInput *>(this);
    RecordsNavigation *navigation = &control->navigation;
    playPageMovie(&g_mpegSurface, &modeMovie[CarPageMovie]);
    navigation->open("ar/wait_other", 0);
    navigation->enter(0);
    scroll->animateScrollTarget();
    pdi1394 *port = currentPortMap();
    while (!control->navigation.isDone()) {
        if (port->tryRefresh(3)) {
            ready = 1;
            break;
        }
        control->navigation.update();
        control->asControl()->onUpdate();
        if (control->expired()) break;
    }
    scroll->runScrollLoop();
    navigation->finish();
    int choice = portReadyCount ? 255 : course;
    SmartIndexT<int> *options = reinterpret_cast<SmartIndexT<int> *>(&firstColor);
    if (ready && !exchangeRaceSelection(firstCar, firstClass, firstColor,
                                        options[1].rawValue(), options[2].rawValue(), &choice))
        ready = 0;
    for (int i = 9; i >= 0; --i) control->asControl()->onUpdate();
    index->setValue(choice);
    return ready;
}

} // namespace gt2k_menu
