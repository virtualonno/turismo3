#define NAME_ENTRY_OWNER
#include <new>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/operator_list.h"
#include "core/menu/control_init_dispatch.h"
#include "core/menu/name_entry.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_resources.h"
#include "core/garage/game_status_view.h"
#include "core/system/audio_rpc.h"
#include "core/system/pdistd_heap.h"

extern "C" {
void registerControllers__Q29gt2k_menu11ControlBase(void *self);
void updateControl(void *page);
void unregisterControllers__Q29gt2k_menu11ControlBase(void *control);
void initLoggerRender__9gt2k_menuv();
void allocShortmenuHeap__FPvi(void *heap, int size);
void freeShortmenuHeap__Fv();
}

namespace gt2k_menu {
class TextBox;
}

extern int openNameEntryDialog(void *page, const char *name, const char *src, char *dst, int maxLen, int a5, int a6);
extern gt2k_menu::TextBox *createNameEntryTextBox(void *owner, const void *def, int unused, const void *arg);
extern void createNameEntryInputText(int unused0, const char *name, int unused1, const gt2k_menu::PageResources *res);

namespace gt2k_menu {

extern int loadControlPage(void *page, const void *path);
extern void unloadControlPage(void *page);
extern int g_loggerRenderFlagA;
extern int g_loggerRenderFlagB;

PageRecord g_nameEntryRecords[1] __attribute__((section(".bss")));
const char *g_nameEntryControlArg __attribute__((section(".sbss"), aligned(8)));
void (*g_nameEntryControlArgFn)(int, const char *, int, const PageResources *) __attribute__((section(".sbss")));

struct NameEntryGameStatus {
    unsigned char pad00[0x78];
    char playerName[16];
};

void NameEntryControl::loadPage() {
    loadControlPage(&pages, "menu/name_entry.mbl");
}

void NameEntryControl::unloadPage() {
    unloadControlPage(&pages);
}

void NameEntryControl::init() {
    PageManager *pmPtr = &pages;
    registerControllers__Q29gt2k_menu11ControlBase(this);
    reinterpret_cast<ControlInitDispatch *>(this)->initSub();
    render.initRoot();
    pmPtr->reset(render.getRoot(), 0);
    PageRecord *recs = g_nameEntryRecords;
    pmPtr->common.setRecords(recs, 1, reinterpret_cast<int>(this));
    pmPtr->local.setRecords(recs, 1, reinterpret_cast<int>(this));
    pmPtr->events.count = 1;
    pmPtr->events.context = this;
    pmPtr->events.entries = reinterpret_cast<PageEvent *>(&g_nameEntryControlArg);
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void NameEntryControl::stop() {
    updateControl(&pages);
    setPageMode(2);
    render.termRoot();
    unregisterControllers__Q29gt2k_menu11ControlBase(this);
}

void NameEntryControl::run(char *out) {
    void *pagePtr = &pages;
    const char *name = "name_entry";
    const char *src = reinterpret_cast<NameEntryGameStatus *>(gt2k_game::getGameStatus())->playerName;
    openNameEntryDialog(pagePtr, name, src, out, 15, 0, 0);
    strcpy(reinterpret_cast<NameEntryGameStatus *>(gt2k_game::getGameStatus())->playerName, out);
}

void NameEntryControl::execute(char *out) {
    loadPage();
    init();
    run(out);
    stop();
    unloadPage();
}

void runNameEntry(void *arg) {
    initLoggerRender__9gt2k_menuv();
    void *heap = pdistd::memalign(64, 0x20000);
    allocShortmenuHeap__FPvi(heap, 0x20000);
    {
        NameEntryControl ctrl;
        ctrl.execute(static_cast<char *>(arg));
        setPageMode(1);
    }
    freeShortmenuHeap__Fv();
    pdistd::free(heap);
}

void initNameEntryRecords() {
    PageRecord &r = g_nameEntryRecords[0];
    r.name = "text_box";
    r.fields[0] = (int)createNameEntryTextBox;
    r.fields[1] = 0;
    r.fields[2] = 0;
    r.fields[3] = 0;
    r.fields[4] = 0;
    g_nameEntryControlArg = "input_text";
    g_nameEntryControlArgFn = createNameEntryInputText;
}

} // namespace gt2k_menu
