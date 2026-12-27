#include <new>
#include "core/menu/smart_index_double_range.h"
#include "core/menu/control_base.h"
#include "core/menu/named_entry.h"
#include "core/menu/page_control.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_resources.h"
#include "core/menu/render_base.h"
#include "core/options/option_control_api.h"
#include "core/system/pdistd_heap.h"
#include "gt3/edition.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"

extern "C" {
extern const char recordsName[] = "menu/records.mbl";
}

namespace gt2k_menu {

extern PageCallback g_recordsBindings[];
extern int g_recordsBindingCount;
extern PageEvent g_recordsCallbacks[];
extern int g_recordsCallbackCount;
extern PageRecord g_recordsRecords[];
extern int g_recordsRecordCount;

void RecordsPage::open() {
    loadControlPage(&pages, recordsName);
}

void RecordsPage::close() {
    unloadControlPage(&pages);
}

void RecordsPage::loadRecords() {
    RecordsNavigation *pm = &pages;
    registerControllers();
    onUpdate();
    render.initRoot();
    pm->reset(render.getRoot(), 0);
    pm->callbacks.entries = g_recordsBindings;
    pm->callbacks.count = g_recordsBindingCount;
    pm->callbacks.context = this;
    pm->events.entries = g_recordsCallbacks;
    pm->events.count = g_recordsCallbackCount;
    pm->events.context = this;
    PageRecord *recs = g_recordsRecords;
    int recCount = g_recordsRecordCount;
    pm->common.setRecords(recs, recCount, reinterpret_cast<int>(this));
    pm->local.setRecords(recs, recCount, reinterpret_cast<int>(this));
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void RecordsPage::unloadRecords() {
    updateControl(&pages);
    setPageMode(2);
    render.termRoot();
    unregisterControllers();
}

void RecordsPage::run() {
    pages.open("records_free_tt", 0);
    pages.enter(0);
    while (!pages.done) {
        pages.update();
        onUpdate();
    }
    pages.close();
}

void RecordsPage::display() {
    open();
    loadRecords();
    run();
    unloadRecords();
    close();
}

class RecordsControl : public ControlBase {
protected:
    void *m_arg;
    int m_reserved;
    RenderBase m_render;
    PageManager m_pageManager;

public:
    RecordsControl(void *arg) : m_arg(arg), m_pageManager(this) {}
};

int launchRecords(void *arg) {
    initLoggerRender();
#if !GT3_STACK_OPTION_HEAP
    void *heap = pdistd::memalign(64, 0x4b000);
    allocShortmenuHeap(heap, 0x4b000);
    {
        RecordsControl control(arg);
        reinterpret_cast<RecordsPage *>(&control)->display();
        setPageMode(1);
    }
    freeShortmenuHeap();
    pdistd::free(heap);
#else
    unsigned char heap[0x80000];
    allocShortmenuHeap(heap, sizeof(heap));
    {
        RecordsControl control(arg);
        reinterpret_cast<RecordsPage *>(&control)->display();
        setPageMode(1);
    }
    freeShortmenuHeap();
#endif
    return 1;
}

} // namespace gt2k_menu
