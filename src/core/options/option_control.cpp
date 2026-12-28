#include <new>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"
#define GT3_EMIT_RECORDS_MENU_ARG_RTTI
#include "core/menu/records_menu_arg.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/option_control.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_cell_type.h"
#include "core/menu/key_config_item.h"
#include "core/menu/name_entry.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_resources.h"
#include "core/options/option_control_api.h"
#include "core/menu/records_navigation.h"
#include "core/menu/render_base.h"
#include "core/system/pdistd_heap.h"
#include "core/system/virtual_slot.h"

struct GarageStatusCopy;

extern "C" {
void __Q29gt2k_menu11PageManagerPv(void *page, void *owner);
void __16GarageStatusCopy(void *copy);
}

GarageStatusCopy *copyGarageStatus(GarageStatusCopy *dst, const GarageStatusCopy *src);

namespace gt2k_menu {

extern PageRecord g_optionRecords[];
extern int g_optionRecordCount;
extern PageValue g_optionValues[];
extern int g_optionValueCount;
extern PageLink g_optionLinks[];
extern int g_optionLinkCount;
extern PageAction g_optionActions[];
extern int g_optionActionCount;
extern PageEvent g_optionEvents[];
extern int g_optionEventCount;

extern const char g_optionPageTable[] __attribute__((aligned(8))) = "menu/option.mbl";

struct OptionControlVtable {
    unsigned char controlAndRenderPrefix[0x288];
    const VirtualSlot *vtable;
    void onInit() {
        const VirtualSlot &slot = vtable[2];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct OptionPageResourcesView {
    unsigned char controlAndDirectoryPrefix[0x3b8];
    PageResources commonResources;
    unsigned char commonTail[0x43c - 0x3b8 - sizeof(PageResources)];
    PageResources localResources;
};

struct OptionPageHandlersView {
    unsigned char pageState[0xb18];
    PageAction *actions;
    int actionCount;
    void *actionContext;
    PageEvent *events;
    int eventCount;
    void *eventContext;
};

struct OptionGameStatus {
    unsigned char recordsPrefix[0x2ff38];
    unsigned char options[1];
};

static inline GarageStatusCopy *currentOptions() {
    OptionGameStatus *status = reinterpret_cast<OptionGameStatus *>(gt2k_game::getGameStatus());
    return reinterpret_cast<GarageStatusCopy *>(status->options);
}

OptionControl::OptionControl() : ControlBase() {
    __Q29gt2k_menu11PageManagerPv(secondPanel, this);
    primary = 0;
    primaryDepth = 0;
    secondary = 0;
    secondaryDepth = 0;
    page = 0;
    selection = 2;
    __16GarageStatusCopy(&values);
    m_resultB = reinterpret_cast<int>(secondPanel);
}

OptionControl::~OptionControl() {}

void loadOptionPage(void *control) {
    loadControlPage((char *)control + 0x2e4, g_optionPageTable);
}

void unloadPage2e4(void *control) {
    unloadControlPage((char *)control + 0x2e4);
}

void OptionControl::init() {
    OptionPageResourcesView *res = reinterpret_cast<OptionPageResourcesView *>(this);
    registerControllers();
    reinterpret_cast<OptionControlVtable *>(this)->onInit();
    RenderBase *renderBase = reinterpret_cast<RenderBase *>(&render);
    PageManager *pageManager = reinterpret_cast<PageManager *>(secondPanel);
    renderBase->initRoot();
    renderBase->setClearMode(1, 0);
    GarageStatusCopy *dst = reinterpret_cast<GarageStatusCopy *>(&values);
    GarageStatusCopy *src = reinterpret_cast<GarageStatusCopy *>(
        reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x2ff38);
    copyGarageStatus(dst, src);
    pageManager->reset(renderBase->getRoot(), 0);
    int recCount = g_optionRecordCount;
    PageRecord *rec = g_optionRecords;
    res->commonResources.setRecords(rec, recCount, reinterpret_cast<int>(this));
    res->localResources.setRecords(rec, recCount, reinterpret_cast<int>(this));
    int valCount = g_optionValueCount;
    PageValue *val = g_optionValues;
    res->commonResources.setValues(val, valCount, reinterpret_cast<int>(this));
    res->localResources.setValues(val, valCount, reinterpret_cast<int>(this));
    int linkCount = g_optionLinkCount;
    PageLink *link = g_optionLinks;
    res->commonResources.setLinks(link, linkCount, reinterpret_cast<int>(this));
    res->localResources.setLinks(link, linkCount, reinterpret_cast<int>(this));
    OptionPageHandlersView *handlers = reinterpret_cast<OptionPageHandlersView *>(pageManager);
    handlers->actions = g_optionActions;
    handlers->actionCount = g_optionActionCount;
    handlers->actionContext = this;
    handlers->events = g_optionEvents;
    handlers->eventCount = g_optionEventCount;
    handlers->eventContext = this;
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void renderOptionControl(void *page) {
    NameEntryControl *ctrl = static_cast<NameEntryControl *>(page);
    updateControl(&ctrl->pages);
    setPageMode(2);
    ctrl->render.termRoot();
    ctrl->unregisterControllers();
}

void OptionControl::pushPrimary(KeyConfigItem *item) {
    primary = item;
    primaryDepth++;
}

void OptionControl::popPrimary() {
    if (--primaryDepth <= 0) {
        primary = 0;
    }
}

void OptionControl::pushSecondary(KeyConfigItem *item) {
    secondary = item;
    secondaryDepth++;
}

void OptionControl::popSecondary() {
    if (--secondaryDepth <= 0) {
        secondary = 0;
    }
}

void runOptionControlInput(void *ctrl) {
    OptionControl *self = reinterpret_cast<OptionControl *>(ctrl);
    copyGarageStatus(reinterpret_cast<GarageStatusCopy *>(&self->values), currentOptions());
    reinterpret_cast<RecordsNavigation *>(self->secondPanel)->open("option", 0);
    reinterpret_cast<RecordsNavigation *>(self->secondPanel)->enter(0);
    while (!reinterpret_cast<RecordsNavigation *>(self->secondPanel)->done) {
        reinterpret_cast<RecordsNavigation *>(self->secondPanel)->update();
        if (self->secondary != 0) {
            self->secondary->update();
        }
        if (self->primary != 0) {
            self->primary->update();
            self->primary->handleConfirm(self->secondary);
        }
        self->updateScreenSaver(&self->render);
        self->onUpdate();
    }
    copyGarageStatus(currentOptions(), reinterpret_cast<const GarageStatusCopy *>(&self->values));
}

void runOptionControl(char *ctrl) {
    loadOptionPage(ctrl);
    reinterpret_cast<OptionControl *>(ctrl)->init();
    runOptionControlInput(ctrl);
    renderOptionControl(ctrl);
    unloadPage2e4(ctrl);
}

int runOptionMenu() {
    initLoggerRender();
#if GT3_STACK_OPTION_HEAP
    unsigned char heap[0x100000];
#else
    void *heap = pdistd::memalign(64, 0x100000);
#endif
    allocShortmenuHeap(heap, 0x100000);
    {
        OptionControl ctrl;
        runOptionControl(reinterpret_cast<char *>(&ctrl));
        setPageMode(1);
    }
    freeShortmenuHeap();
#if !GT3_STACK_OPTION_HEAP
    pdistd::free(heap);
#endif
    return 1;
}

struct OptionControlState {
    unsigned char controlBase[0x134];
    unsigned char renderState[0x1b0];
    unsigned char pagePanel[0xb5c];
    KeyConfigItem *primary;
    int primaryDepth;
    KeyConfigItem *secondary;
    int secondaryDepth;
    int activePage;
    int currentSelection;
    unsigned char optionValues[4];

    int getFieldE54() const;
    void setFieldE54(int value);
    int getFieldE50() const;
    void setFieldE50(int value);
    void *getSubE58();
    void *getSub2E4();
    void *getSub134();
};

int OptionControlState::getFieldE54() const {
    return currentSelection;
}

void OptionControlState::setFieldE54(int value) {
    currentSelection = value;
}

int OptionControlState::getFieldE50() const {
    return activePage;
}

void OptionControlState::setFieldE50(int value) {
    activePage = value;
}

void *OptionControlState::getSubE58() {
    return optionValues;
}

void *OptionControlState::getSub2E4() {
    return pagePanel;
}

void *OptionControlState::getSub134() {
    return renderState;
}

int g_optionEventCount = 2;

} // namespace gt2k_menu

__asm__(".globl _GLOBAL_$F$_9gt2k_menu$g_optionEventCount\n"
        "_GLOBAL_$F$_9gt2k_menu$g_optionEventCount = _GLOBAL_$F$_9gt2k_menu$g_optionPageTable\n");
