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
class Slider;

class SettingControl : public ControlBase {
public:
    RenderBase render;
    PageManager pages;
    GarageCar car;
    Slider *gearSliders[8]; // gears 1 to 7, then the final drive
    Button *gearAutoLevel;
    int gearScrollState;
    unsigned char gearSliderState[0x20];
    int gearAutoEnabled;
    int step;  // what runSettingMenu does next: 1 loads settings, 2 saves them
    int saved; // the garage car has taken a change

    SettingControl();
    int selection() const { return step; }
};

} // namespace gt2k_menu

#include "core/menu/operator_list.h"
#include "core/menu/button_cell_type.h"
#include "core/garage/race_category.h"
#include "core/garage/setting_archive.h"
#include "core/menu/menu_entry.h"
#include "core/menu/page_resources.h"
#include "core/menu/race_record_dialog.h"
#include "core/garage/tuning_garage.h"
#include "core/menu/records_navigation.h"
#include "core/menu/tuning_slider_values.h"
#include "core/menu/widget_record.h"
#include "core/system/pdistd_heap.h"

struct GarageCarEntry;
extern GarageCarEntry *copyCarEntry(GarageCarEntry *dest, const GarageCarEntry *src);
void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();
const char *raceCategoryPrefix(int category);

// The garage unit that owns the constructor binds it under its session cell name.
__asm__("__9GarageCar = __14SessionCarCell\n"
        ".globl _GLOBAL_$F$_vt$Q29gt2k_menu14SettingControl\n"
        "_GLOBAL_$F$_vt$Q29gt2k_menu14SettingControl = _GLOBAL_$F$_9gt2k_menu$g_settingPageTable\n");

extern "C" void updateControl(void *ptr);

namespace gt2k_menu {

extern void loadControlPage(void *page, const void *path);
extern void unloadControlPage(void *ptr);
extern void initLoggerRender();
extern int g_loggerRenderFlagA;
extern int g_loggerRenderFlagB;

struct TuningPageEntry;

extern WidgetRecord g_settingRecords[];
extern int g_settingRecordCount;
extern SliderValue g_settingValues[];
extern int g_settingValueCount;
extern PageAction g_settingActions[];
extern int g_settingActionCount;
extern MenuEntry_8 g_settingCallbacks[];
extern int g_settingCallbackCount;
extern TuningPageEntry g_settingEvents[];
extern int g_settingEventCount;

extern const char g_settingPageTable[] __attribute__((aligned(8))) = "menu/setting.mbl";

SettingControl::SettingControl() : pages(this), step(0), saved(0) {}

void loadSettingPage(void *control) {
    loadControlPage(&static_cast<SettingControl *>(control)->pages, g_settingPageTable);
}

} // namespace gt2k_menu

extern "C" {

void closeSettingPage(gt2k_menu::SettingControl *control) {
    gt2k_menu::unloadControlPage(&control->pages);
}

void prepareSettingPage(gt2k_menu::SettingControl *control) {
    using namespace gt2k_menu;
    RenderBase *render = &control->render;
    PageManager *pm = &control->pages;
    control->registerControllers();
    control->onUpdate();
    render->initRoot();
    render->setClearMode(1, 0);
    pm->reset(render->getRoot(), 0);
    pm->setEventsInline(reinterpret_cast<PageEvent *>(g_settingActions), g_settingActionCount, control);
    pm->setActionsInline(reinterpret_cast<PageAction *>(g_settingCallbacks), g_settingCallbackCount, control);
    pm->setRecordsInline(g_settingRecords, g_settingRecordCount, reinterpret_cast<int>(control));
    PageValue *vals = g_settingValues;
    int valCount = g_settingValueCount;
    pm->common.setValues(vals, valCount, reinterpret_cast<int>(control));
    pm->local.setValues(vals, valCount, reinterpret_cast<int>(control));
    pm->setBindingsInline(reinterpret_cast<PageBinding *>(g_settingEvents), g_settingEventCount, control);
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void teardownDemoOperationPage(gt2k_menu::SettingControl *control) {
    updateControl(&control->pages);
    setPageMode(2);
    control->render.termRoot();
    control->unregisterControllers();
}

void configureSettingPage(gt2k_menu::SettingControl *control, int showWarning) {
    const GarageCarEntry *car = getSession()->settingCar;
    if (car != 0) {
        copyCarEntry(reinterpret_cast<GarageCarEntry *>(&control->car), car);
    }
    gt2k_menu::RecordsNavigation &nav = reinterpret_cast<gt2k_menu::RecordsNavigation &>(control->pages);
    nav.open("root", 0);
    nav.enter(0);
    if (showWarning != 0) {
        nav.push(0);
        nav.open("load_warning", 0);
        nav.enter(0);
    }
    while (control->pages.done == 0) {
        nav.update();
        control->onUpdate();
    }
}

int runSettingPage(gt2k_menu::SettingControl *control, int showWarning) {
    gt2k_menu::loadSettingPage(control);
    prepareSettingPage(control);
    configureSettingPage(control, showWarning);
    teardownDemoOperationPage(control);
    closeSettingPage(control);
    return control->saved;
}

} // extern "C"

namespace gt2k_menu {

struct SettingCar {
    void *links[3];
    SavedEquipment equipment;
};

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
                SettingControl control;
                result = runSettingPage(&control, applied) || result;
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
            SettingCar *car = reinterpret_cast<SettingCar *>(getSession()->settingCar);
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
            SettingCar *car = reinterpret_cast<SettingCar *>(getSession()->settingCar);
            if (car) {
                SettingArchive archive;
                copySettings(&archive, &car->equipment);
                g_settingArchive = &archive;
                RaceRecordCode code;
                RaceCategory category;
                parseRaceCode(getSession()->raceName, &category, &code.index);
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
