#define GT3_EMIT_GARAGE_CAR_VTABLES
#include <new>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/garage/reguration_result.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/control_base.h"
#include "core/menu/page_manager.h"
#include "core/menu/render_base.h"

namespace gt2k_menu {

class Button;
class Item;
class Slider;

class SettingControl : public ControlBase {
public:
    RenderBase render;
    PageManager pages;
    GarageCar car;
    Slider *gearSliders[8]; // gears 1 to 7, then the final drive
    Button *gearAutoLevel;
    int field1094;
    unsigned char pad1098[0x20];
    int field10b8;
    int step;  // what runSettingMenu does next: 1 loads settings, 2 saves them
    int saved; // the garage car has taken a change

    SettingControl();
};

} // namespace gt2k_menu

#include "core/menu/operator_list.h"
#include "core/menu/button_cell_type.h"
#include "core/garage/garage_car_base_info.h"
#include "core/garage/garage_car_cell.h"
#include "core/garage/race_category.h"
#include "core/garage/setting_archive.h"
#include "core/menu/control_init_dispatch.h"
#include "core/menu/object_layouts.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_resources.h"
#include "core/menu/race_record_dialog.h"
#include "core/garage/game_status_view.h"
#include "core/menu/records_navigation.h"
#include "core/menu/render_base.h"
#include "core/menu/tuning_slider_values.h"
#include "core/menu/widget_record.h"
#include "core/system/pdistd_heap.h"
#include "core/system/virtual_slot.h"

struct GarageCarEntry;
extern GarageCarEntry *copyCarEntry(GarageCarEntry *dst, const GarageCarEntry *src);
void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();
const char *raceCategoryPrefix(int category);

// The garage unit that owns the constructor binds it under its session cell name.
__asm__("__9GarageCar = __14SessionCarCell\n"
        "settingMenuCarInfoVt = _vt$9GarageCar$14CarInformation\n"
        "settingMenuCarVt = _vt$9GarageCar\n"
        "settingMenuCarCellVt = _vt$Q29gt2k_menut4Cell1Z9GarageCar\n"
        ".globl _GLOBAL_$F$_vt$Q29gt2k_menu14SettingControl\n"
        "_GLOBAL_$F$_vt$Q29gt2k_menu14SettingControl = _GLOBAL_$F$_9gt2k_menu$g_settingPageTable\n");

extern "C" {
extern char settingMenuCarInfoVt[];
extern char settingMenuCarVt[];
extern char settingMenuCarCellVt[];
void destroyCellValue(void *value, int flags) __asm__("_$_14CarInformation");
void destroyCellBase(void *, int) __asm__("_$_Q29gt2k_menu5pCell");
void registerControllers__Q29gt2k_menu11ControlBase(void *self);
void unregisterControllers__Q29gt2k_menu11ControlBase(void *self);
void termRoot__Q29gt2k_menu10RenderBase(void *render);
void updateControl(void *ctrl);
}

namespace gt2k_menu {

extern void loadControlPage(void *page, const void *path);
extern void unloadControlPage(void *page);
extern void initLoggerRender();
extern int g_loggerRenderFlagA;
extern int g_loggerRenderFlagB;

extern WidgetRecord g_settingRecords[];
extern int g_settingRecordCount;
extern SliderValue g_settingValues[];
extern int g_settingValueCount;
extern PageAction g_settingActions[];
extern int g_settingActionCount;
extern PageCallback g_settingCallbacks[];
extern int g_settingCallbackCount;
extern PageEvent g_settingEvents[];
extern int g_settingEventCount;

extern const char g_settingPageTable[] __attribute__((aligned(8))) = "menu/setting.mbl";

} // namespace gt2k_menu

namespace gt2k_menu {

SettingControl::SettingControl() : pages(this), step(0), saved(0) {}

void loadSettingPage(void *control) {
    loadControlPage((char *)control + 0x2e4, g_settingPageTable);
}

struct SettingRenderView {
    unsigned char pad00[0x04];
    unsigned char root[0x28];
    unsigned char pad2c[0x3c - 0x2c];
    int visible;
    int clearMode;
};

struct SettingPageManager {
    unsigned char pad000[0xd4];
    PageResources resourcesA;
    PageResources resourcesB;
    unsigned char pad1dc[0xb00 - 0x1dc];
    PageEvent *events;
    int eventCount;
    void *eventOwner;
    unsigned char padB0c[0xb18 - 0xb0c];
    PageAction *actions;
    int actionCount;
    void *actionOwner;
    PageCallback *callbacks;
    int callbackCount;
    void *callbackOwner;
};

struct SettingPageLayout {
    unsigned char control[0x28c];
    SettingRenderView render;
    unsigned char pad2d0[0x2e4 - 0x2d0];
    SettingPageManager pm;
};

} // namespace gt2k_menu

struct SettingSessionState {
    unsigned char pad000[0x540];
    const GarageCarEntry *car;
};

struct SettingPageControl {
    unsigned char pad000[0x288];
    const VirtualSlot *vtable;
    unsigned char pad28c[0x2e4 - 0x28c];
    gt2k_menu::RecordsNavigation nav;
    unsigned char carBuffer[0x27c];

    void updateFrame() {
        const VirtualSlot &slot = vtable[2];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

extern "C" {

void closeSettingPage(gt2k_menu::SettingControl *control) {
    gt2k_menu::unloadControlPage(&control->pages);
}

void prepareSettingPage(char *raw) {
    using namespace gt2k_menu;
    SettingPageLayout *self = reinterpret_cast<SettingPageLayout *>(raw);
    SettingRenderView *render = &self->render;
    SettingPageManager *pm = &self->pm;
    PageResources *resA = &pm->resourcesA;
    PageResources *resB = &pm->resourcesB;
    registerControllers__Q29gt2k_menu11ControlBase(self);
    reinterpret_cast<ControlInitDispatch *>(self)->initSub();
    reinterpret_cast<RenderBase *>(render)->initRoot();
    render->clearMode = 0;
    render->visible = 1;
    reinterpret_cast<PageManager *>(pm)->reset(render->root, 0);
    pm->actions = g_settingActions;
    pm->actionCount = g_settingActionCount;
    pm->actionOwner = self;
    pm->callbacks = g_settingCallbacks;
    pm->callbackCount = g_settingCallbackCount;
    pm->callbackOwner = self;
    PageRecord *recs = g_settingRecords;
    int recCount = g_settingRecordCount;
    resA->setRecords(recs, recCount, reinterpret_cast<int>(self));
    resB->setRecords(recs, recCount, reinterpret_cast<int>(self));
    PageValue *vals = g_settingValues;
    int valCount = g_settingValueCount;
    resA->setValues(vals, valCount, reinterpret_cast<int>(self));
    resB->setValues(vals, valCount, reinterpret_cast<int>(self));
    pm->events = g_settingEvents;
    pm->eventCount = g_settingEventCount;
    pm->eventOwner = self;
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void teardownDemoOperationPage(char *pageObj) {
    updateControl(pageObj + 740);
    setPageMode(2);
    termRoot__Q29gt2k_menu10RenderBase(pageObj + 652);
    unregisterControllers__Q29gt2k_menu11ControlBase(pageObj);
}

void configureSettingPage(SettingPageControl *control, int showWarning) {
    SettingSessionState *session = reinterpret_cast<SettingSessionState *>(
        reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x307c8);
    if (session->car != 0) {
        copyCarEntry(reinterpret_cast<GarageCarEntry *>(control->carBuffer), session->car);
    }
    control->nav.open("root", 0);
    control->nav.enter(0);
    if (showWarning != 0) {
        control->nav.push(0);
        control->nav.open("load_warning", 0);
        control->nav.enter(0);
    }
    while (control->nav.done == 0) {
        control->nav.update();
        control->updateFrame();
    }
}

int runSettingPage(gt2k_menu::SettingControl *control, int showWarning) {
    gt2k_menu::loadSettingPage(control);
    prepareSettingPage(reinterpret_cast<char *>(control));
    configureSettingPage(reinterpret_cast<SettingPageControl *>(control), showWarning);
    teardownDemoOperationPage(reinterpret_cast<char *>(control));
    closeSettingPage(control);
    return control->saved;
}

} // extern "C"

namespace gt2k_menu {

struct SettingMenuCar {
    unsigned char raw[0x230];
    ~SettingMenuCar() {
        char *cell = reinterpret_cast<char *>(raw);
        *reinterpret_cast<char **>(cell + 492) = settingMenuCarInfoVt;
        *reinterpret_cast<char **>(cell + 8) = settingMenuCarVt;
        destroyCellValue(cell + 16, 0);
        *reinterpret_cast<char **>(cell + 8) = settingMenuCarCellVt;
        destroyCellBase(cell, 2);
    }
};

// SettingControl with the destructor this unit expands in place.
class SettingMenuControl {
    ControlBase base;
    RenderBase render;
    PageManager pages;
    SettingMenuCar car;
    unsigned char settings[0x4c];
    int m_selection;
    int m_result;
public:
    SettingMenuControl() __asm__("__Q29gt2k_menu14SettingControl");
    int selection() const { return m_selection; }
};

struct SettingCar {
    void *links[3];
    SavedEquipment equipment;
};

struct SettingSession {
    char state[68];
    char raceCode[1344 - 68];
    SettingCar *car;
};

static inline SettingSession *settingSession() {
    return reinterpret_cast<SettingSession *>(reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x307c8);
}

static inline void copySettings(SettingArchive *archive, const SavedEquipment *equipment) {
    copyEquipment(reinterpret_cast<CarEquipmentState *>(&archive->storage),
                  reinterpret_cast<const CarEquipmentState *>(equipment));
}

enum SettingStep { SETTING_EDIT, SETTING_LOAD, SETTING_SAVE };

// Alternates between the setting page and its load and save dialogs until the page is left.
int runSettingMenu(unsigned long courseKey, void *race) {
    int result = 0;
    int step = SETTING_EDIT;
    int done = 0;
    int applied = 0;
    while (!done) {
        switch (step) {
        case SETTING_EDIT: {
            initLoggerRender();
            void *heap = pdistd::memalign(64, 0x40000);
            allocShortmenuHeap(heap, 0x40000);
            {
                SettingMenuControl control;
                result = runSettingPage(reinterpret_cast<SettingControl *>(&control), applied) || result;
                setPageMode(1);
                step = control.selection();
                if (step == SETTING_EDIT)
                    done = 1;
            }
            freeShortmenuHeap();
            pdistd::free(heap);
            break;
        }
        case SETTING_LOAD: {
            SettingCar *car = settingSession()->car;
            if (car) {
                SettingArchive archive;
                g_settingArchive = &archive;
                unsigned long carId = car->equipment.carId;
                SavedEquipment *equipment = &car->equipment;
                if (runRecordDialog(RECORD_DIALOG_LOAD_SETTING, courseKey, carId, 0, 0, 0, 0, 0, 0)) {
                    applied = archive.applyToCar(reinterpret_cast<CarEquipmentState *>(equipment)) != 0;
                    result = 1;
                }
            }
            step = SETTING_EDIT;
            setPageMode(1);
            break;
        }
        case SETTING_SAVE: {
            SettingCar *car = settingSession()->car;
            if (car) {
                SettingArchive archive;
                copySettings(&archive, &car->equipment);
                g_settingArchive = &archive;
                RaceRecordCode code;
                RaceCategory category;
                parseRaceCode(settingSession()->raceCode, &category, &code.index);
                code.prefix = raceCategoryPrefix(category);
                CourseArena *arena = lendCourseArena(race);
                void *storage = arena->alloc();
                unsigned long carId = car->equipment.carId;
                runRecordDialog(RECORD_DIALOG_SAVE_SETTING, courseKey, carId, &code, storage, arena->capacity(), 0, 0, 0);
                arena->free(storage);
            }
            step = SETTING_EDIT;
            setPageMode(1);
            break;
        }
        }
    }
    return result;
}

} // namespace gt2k_menu
