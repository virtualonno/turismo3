#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/garage/tuning_garage.h"
#include "gt3/edition.h"
#include "core/menu/page_movies.h"
#include "core/menu/arcade_control.h"
#include "core/menu/control_base.h"
#include "core/menu/mpeg_surface.h"
#include "core/menu/page_resources.h"
#include "core/menu/records_navigation.h"
#include "core/menu/scroll_loop.h"
#include "core/graphics/pgl.h"

class GameObject;
void setGameObject(GameObject *object);

struct PageListStack;
void selectPageListIndex(PageListStack *stack, int index);
int pageRouterSavedResult(unsigned);
extern "C" int setPageMode(int);
extern "C" void playPageMovie(MpegSurface *, const void *);

namespace gt2k_menu {

extern MpegSurface g_mpegSurface;

struct ArcadeSettings {
    char options[0x5e0];
    int level;
};

static inline ArcadeSettings *settings() {
    return reinterpret_cast<ArcadeSettings *>(getSession());
}

extern int g_menuRenderBlocked;

struct ArcadeHistory {
#if !GT3_DUAL_MPEG_RPC
    char prefix[0x3a40];
#else
    char prefix[0x3a60];
#endif
    ResourceChild *levelIds[4];
    ResourceChild *areaIds[6];
    ResourceChild *classIds[7];
};

struct ModePage {
    RecordsNavigation navigation;
};

struct ModeControl {
    unsigned char base[sizeof(ControlBase)];
    char render[88];
    ModePage page;
};

int ArcadeControl::selectMode(int) {
    ModeControl *control = reinterpret_cast<ModeControl *>(this);
    ScrollLoopControl *scroll = reinterpret_cast<ScrollLoopControl *>(this);
    ModePage *page = &control->page;
    playPageMovie(&g_mpegSurface, &modeMovie[ModePageMovie]);
    control->page.navigation.open("ar/top", 0);
    control->page.navigation.enter(0);
    scroll->animateScrollTarget();
    PageResources *resources = page->navigation.getResources();
    ArcadeHistory *history = reinterpret_cast<ArcadeHistory *>(this);

    if (!history->levelIds[0]) history->levelIds[0] = resources->hiddenChild("history_level_easy");
    if (!history->levelIds[1]) history->levelIds[1] = resources->hiddenChild("history_level_normal");
    if (!history->levelIds[2]) history->levelIds[2] = resources->hiddenChild("history_level_hard");
    if (!history->levelIds[3]) history->levelIds[3] = resources->hiddenChild("history_level_pro");

    if (!history->areaIds[0]) history->areaIds[0] = resources->hiddenChild("history_area_a");
    if (!history->areaIds[1]) history->areaIds[1] = resources->hiddenChild("history_area_b");
    if (!history->areaIds[2]) history->areaIds[2] = resources->hiddenChild("history_area_c");
    if (!history->areaIds[3]) history->areaIds[3] = resources->hiddenChild("history_area_d");
    if (!history->areaIds[4]) history->areaIds[4] = resources->hiddenChild("history_area_e");
    if (!history->areaIds[5]) history->areaIds[5] = resources->hiddenChild("history_area_f");

    if (!history->classIds[0]) history->classIds[0] = resources->hiddenChild("history_class_c");
    if (!history->classIds[1]) history->classIds[1] = resources->hiddenChild("history_class_b");
    if (!history->classIds[2]) history->classIds[2] = resources->hiddenChild("history_class_a");
    if (!history->classIds[3]) history->classIds[3] = resources->hiddenChild("history_class_s");
    if (!history->classIds[4]) history->classIds[4] = resources->hiddenChild("history_class_dirt");
    if (!history->classIds[5]) history->classIds[5] = resources->hiddenChild("history_class_home_garage");
    if (!history->classIds[6]) history->classIds[6] = resources->hiddenChild("history_class_guest_garage");

    while (!control->page.navigation.isDone()) {
        control->page.navigation.update();
        reinterpret_cast<ControlBase *>(control)->onUpdate();
    }
    int result = control->page.navigation.getResult();
    if (result) {
        scroll->runScrollLoop();
        control->page.navigation.finish();
    } else {
        if (pglGetField() == 3) setPageMode(1);
        g_menuRenderBlocked = 1;
        control->page.navigation.finish();
        setPageMode(2);
        setGameObject(0);
    }
    return result;
}

int ArcadeControl::selectLevel(int) {
    RecordsNavigation *page = reinterpret_cast<RecordsNavigation *>(prefix + 0x2e4);
    ScrollLoopControl *scroll = reinterpret_cast<ScrollLoopControl *>(this);
    playPageMovie(&g_mpegSurface, &modeMovie[LevelPageMovie]);
    page->open("ar/level", 0);
    page->enter(0);
    selectPageListIndex(reinterpret_cast<PageListStack *>(page), settings()->level);
    scroll->animateScrollTarget();
    while (!reinterpret_cast<RecordsNavigation *>(prefix + 0x2e4)->done) {
        page->update();
        reinterpret_cast<ControlBase *>(this)->onUpdate();
    }
    scroll->runScrollLoop();
    page->finish();
    setPageMode(2);
    ArcadeSettings *status = settings();
    status->level = pageRouterSavedResult(reinterpret_cast<unsigned>(page));
    return page->result;
}

int ArcadeControl::showGoodies(int) {
    RecordsNavigation *page = reinterpret_cast<RecordsNavigation *>(prefix + 0x2e4);
    ScrollLoopControl *scroll = reinterpret_cast<ScrollLoopControl *>(this);
    g_mpegSurface.setPaused(1);
    page->open("ar/goodies", 0);
    page->enter(0);
    scroll->animateScrollTarget();
    while (!reinterpret_cast<RecordsNavigation *>(prefix + 0x2e4)->done) {
        page->update();
        reinterpret_cast<ControlBase *>(this)->onUpdate();
    }
    scroll->runScrollLoop();
    page->finish();
    setPageMode(2);
    int result = page->result;
    g_mpegSurface.setPaused(0);
    return result;
}

} // namespace gt2k_menu

