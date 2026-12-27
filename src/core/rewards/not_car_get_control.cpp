#include <new>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/operator_list.h"
#include "core/hud/prize_model_context_types.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/paged_control_base.h"
#include "core/rewards/prize_control_base_type.h"
#include "core/rewards/not_car_get_control.h"
#include "core/system/pdistd_heap.h"
#include "core/system/video_mode.h"

void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();

namespace gt2k_menu {

void initLoggerRender();
extern const char g_notCarGetPageTable[];

void NotCarGetControl::loadPage() {
    loadControlPage(&m_pageManager, g_notCarGetPageTable);
}

void NotCarGetControl::unloadPage() {
    unloadControlPage(&m_pageManager);
}

extern const char g_notCarGetPageTable[] = "menu/not_get_car.mbl";

void NotCarGetControl::init() {
    registerControllers();
    onUpdate();
    m_render.initRoot();
    m_render.setClearMode(1, 0);
    m_render.setFadeEnabled(0);
    m_pageManager.reset(m_render.getRoot(), 0);
    m_pageManager.setRecordsInline(0, 0, reinterpret_cast<int>(this));
    m_pageManager.setEventsInline(0, 0, this);
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void NotCarGetControl::finish() {
    updateControl(&m_pageManager);
    m_render.termRoot();
    setPageMode(2);
    unregisterControllers();
}

void NotCarGetControl::runPage() {
    RecordsNavigation *nav = navigation();
    onUpdate();
    resetReplayOwner(nav, 1);
    nav->open("not_car_get", 0);
    nav->enter(0);
    resetReplayOwner(nav, 0);
    setPageMode(VideoFrameRate / 4);
    while (!m_pageManager.isDone()) {
        nav->update();
        onUpdate();
    }
    nav->close();
}

void NotCarGetControl::execute() {
    loadPage();
    init();
    runPage();
    finish();
    unloadPage();
}

// Returns 0 when there is no memory to show the page.
int launchNotCarGet() {
    initLoggerRender();
    void *heap = pdistd::memalign(64, 0x40000);
    if (heap == 0) {
        return 0;
    }
    allocShortmenuHeap(heap, 0x40000);
    {
        NotCarGetControl ctrl;
        ctrl.execute();
        setPageMode(1);
    }
    freeShortmenuHeap();
    pdistd::free(heap);
    return 1;
}

} // namespace gt2k_menu
