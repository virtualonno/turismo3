#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/system/unit_arena.h"
extern UnitArena<64> raceModelArena;
#include "core/race/race_camera_base.h"
#include "core/hud/race_display_types.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/control_base.h"
#include "core/menu/page_manager.h"
#include "core/menu/render_base.h"
#include "core/menu/shortmenu_page.h"
#include "core/race/game_object.h"
#include "core/system/iop_load_module.h"
#include "gt3/edition.h"
#include <new>

extern "C" {
void updateControl(void *ptr);
void unregisterControllers__Q29gt2k_menu11ControlBase(void *control);
}

extern void setGameObject(GameObject *object);
extern void advanceGarageRandom(int count);

struct ShortmenuHeapView {
    unsigned char pad[652];
    unsigned int heap;
};

struct ShortMenuFilterState {
    int pad00;
    int exitDisabled;
    int settingDisabled;
    int freeSessionDisabled;
    int pad10;
    int pad14;
    int loggerEnabled;
    int ghostEnabled;
    int replayEnabled;
};

extern ShortMenuFilterState *g_shortMenuTextState;

#if !GT3_SAVED_GAME_RESUME
int allowShortMenuItem(void *unused, const char *name);
#define SHORTMENU_ROOT_ENTRY ((void *)allowShortMenuItem)
#else
int isShortMenuItemEnabled(void *unused, const char *name);
#define SHORTMENU_ROOT_ENTRY ((void *)isShortMenuItemEnabled)
#endif

void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();

namespace gt2k_menu {

extern int loadControlPage(void *ptr, const void *file);
extern void unloadControlPage(void *ptr);
extern void *const g_shortmenuRootTable[18];
extern PageEvent g_shortmenuEvents[];
extern PageRecord g_shortmenuRecords[];
extern int g_loggerRenderFlagA, g_loggerRenderFlagB;
void initLoggerRender();

struct PageBinding {
    const char *name;
    void *table;
    int count;

    PageBinding(const char *n, void *t, int c) : name(n), table(t), count(c) {}
};

extern int licenseBindingCount;
extern PageBinding g_shortmenuBindings[1];

extern int g_shortmenuEventCount;
extern int g_shortmenuRecordCount;

struct ShortmenuRenderInit : public RenderBase {
    int field58;
    int field5c;

    ShortmenuRenderInit();
    virtual void onShortmenuRenderKey();
    RenderBase *asRenderBase() { return this; }
    void setRenderPaused(int paused) { field5c = paused; }
};

class ShortmenuControl : public ControlBase {
protected:
    void *m_heapPtr;
    ShortmenuRenderInit m_render;
    PageManager m_panel;
    const char *m_param;

public:
    ShortmenuControl();

    void initPanel(const void *arg);
    void start();
    void run();
    void execute(const char *name, int flag);
};

ShortmenuControl::ShortmenuControl()
    : ControlBase(), m_render(), m_panel(this) {
    m_heapPtr = 0;
    m_param = 0;
}

void ShortmenuControlOps::allocHeap(void *ptr, int size) {
    if (heap != 0) {
        freeShortmenuHeap();
    }
    heap = ptr;
    allocShortmenuHeap(ptr, size);
}

} // namespace gt2k_menu

void releaseShortmenuHeap(unsigned int param_0) {
    freeShortmenuHeap();
    reinterpret_cast<ShortmenuHeapView *>(param_0)->heap = 0;
    return;
}

#if !GT3_SAVED_GAME_RESUME
// The original short menu checks replay playback, but has no save_replay test.
int allowShortMenuItem(void *, const char *name) {
    ShortMenuFilterState *state = g_shortMenuTextState;
    if (!strcmp(name, "replay") && !state->replayEnabled) return 0;
    if (!strcmp(name, "save_ghost") && !state->ghostEnabled) return 0;
    if (!strcmp(name, "data_logger") && !state->loggerEnabled) return 0;
    if (!strcmp(name, "setting") && state->settingDisabled) return 0;
    if (!strcmp(name, "save_setting") && state->settingDisabled) return 0;
    if (!strcmp(name, "load_setting") && state->settingDisabled) return 0;
    if (!strcmp(name, "exit") && state->exitDisabled) return 0;
    if (!strcmp(name, "save_game") && state->exitDisabled) return 0;
    if (!strcmp(name, "free_session") && state->freeSessionDisabled) return 0;
    return 1;
}
#else
int isShortMenuItemEnabled(void *unused, const char *name) {
    ShortMenuFilterState *st = g_shortMenuTextState;
    if (strcmp(name, "replay") == 0 && st->replayEnabled == 0) {
        return 0;
    }
    if (strcmp(name, "save_replay") == 0 && st->replayEnabled == 0) {
        return 0;
    }
    if (strcmp(name, "save_ghost") == 0 && st->ghostEnabled == 0) {
        return 0;
    }
    if (strcmp(name, "data_logger") == 0 && st->loggerEnabled == 0) {
        return 0;
    }
    if (strcmp(name, "setting") == 0 && st->settingDisabled != 0) {
        return 0;
    }
    if (strcmp(name, "save_setting") == 0 && st->settingDisabled != 0) {
        return 0;
    }
    if (strcmp(name, "load_setting") == 0 && st->settingDisabled != 0) {
        return 0;
    }
    if (strcmp(name, "exit") == 0 && st->exitDisabled != 0) {
        return 0;
    }
    if (strcmp(name, "save_game") == 0 && st->exitDisabled != 0) {
        return 0;
    }
    if (strcmp(name, "free_session") == 0 && st->freeSessionDisabled != 0) {
        return 0;
    }
    return 1;
}
#endif

namespace gt2k_menu {

int licenseBindingCount __attribute__((aligned(8))) = 1;

PageBinding g_shortmenuBindings[1] = {
    PageBinding("root", const_cast<void **>(g_shortmenuRootTable), 18),
};

extern void *const g_shortmenuRootTable[18] = {
    SHORTMENU_ROOT_ENTRY, SHORTMENU_ROOT_ENTRY, SHORTMENU_ROOT_ENTRY,
    SHORTMENU_ROOT_ENTRY, SHORTMENU_ROOT_ENTRY, SHORTMENU_ROOT_ENTRY,
    SHORTMENU_ROOT_ENTRY, SHORTMENU_ROOT_ENTRY, SHORTMENU_ROOT_ENTRY,
    SHORTMENU_ROOT_ENTRY, SHORTMENU_ROOT_ENTRY, SHORTMENU_ROOT_ENTRY,
    SHORTMENU_ROOT_ENTRY, SHORTMENU_ROOT_ENTRY, SHORTMENU_ROOT_ENTRY,
    SHORTMENU_ROOT_ENTRY, SHORTMENU_ROOT_ENTRY, SHORTMENU_ROOT_ENTRY,
};

void ShortmenuControl::initPanel(const void *arg) {
    m_panel.reset(m_render.asRenderBase()->getRoot(), 0);
    loadControlPage(&m_panel, arg);
    m_panel.setBindingsInline(g_shortmenuBindings, 1, this);
}

void ShortmenuPageOps::releasePage() {
    void *ctrl = &pages;
    updateControl(ctrl);
    unloadControlPage(ctrl);
}

void ShortmenuControl::start() {
    initLoggerRender();
    registerControllers();
    onUpdate();
    reinterpret_cast<ShortmenuRenderOps *>(&m_render)->init();
    m_render.asRenderBase()->setClearMode(1, 0);
    m_panel.setEventsInline(g_shortmenuEvents, g_shortmenuEventCount, this);
    m_panel.setRecordsInline(g_shortmenuRecords, g_shortmenuRecordCount, reinterpret_cast<int>(this));
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void ShortmenuPageOps::finish() {
    updateControl(&pages);
    setPageMode(2);
    reinterpret_cast<ShortmenuRenderOps *>(&render)->step();
    unregisterControllers__Q29gt2k_menu11ControlBase(this);
}

void ShortmenuControl::run() {
    RecordsNavigation *nav = reinterpret_cast<RecordsNavigation *>(&m_panel);
    nav->enter(0);
    if (m_param) {
        nav->push(0);
        nav->open(m_param, 0);
        nav->enter(0);
    }
    while (!m_panel.isDone()) {
        nav->update();
        onUpdate();
        // JP has no garage random stream to advance.
#if GT3_GARAGE_RANDOM_STREAM
        advanceGarageRandom(1);
#endif
    }
    m_render.setRenderPaused(0);
    setPageMode(2);
    setGameObject(0);
    setPageMode(2);
}

void ShortmenuControl::execute(const char *name, int flag) {
    start();
    reinterpret_cast<RecordsNavigation *>(&m_panel)->open(name, flag);
    run();
    reinterpret_cast<ShortmenuPageOps *>(this)->finish();
}

} // namespace gt2k_menu
