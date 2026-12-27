#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/camera/menu_car_camera.h"
#include "core/garage/trial_record.h"
#include "core/menu/arcade_control.h"
#include "core/menu/arcade_item_owners.h"
#include "core/menu/arcade_labels.h"
#include "core/menu/driver_select_pages.h"
#include "core/menu/item_state.h"
#include "core/menu/mini_cursor.h"
#include "core/menu/mpeg_surface.h"
#include "core/menu/object.h"
#include "core/menu/page_layout.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_resources.h"
#include "core/menu/records_menu_arg.h"
#include "core/menu/records_navigation.h"
#include "core/menu/scroll_arrows.h"
#include "core/menu/scroll_loop.h"
#include "core/menu/selection_cursor_host.h"
#include "core/menu/selection_widgets.h"
#include "core/menu/smart_skip_index.h"
#include "core/menu/time_trial.h"
#include "core/menu/trial_cross_bar.h"
#include "core/race/race_units.h"
#include "core/race/show_room_car.h"
#include "core/system/pdistd_print_format.h"
#include "gt3/edition.h"

extern void formatResultTime(char *out, int time);
extern void selectCarPreviewCode(void *mgr, const char *code);
extern void playMenuSe(int soundId);
extern void createAsyncLoadBuffer(int size);
extern void releaseAsyncLoadBuffer();
extern "C" int setPageMode(int);
extern "C" void playArcadeCarPanelExit(void *menu);
extern "C" void playArcadeCarPanelEnter(void *menu);

struct TransitiveObj;

namespace gt2k_menu {

extern MpegSurface g_mpegSurface;
typedef void (TimeTrialResources::*TrialMiniFormatter)(char *, int) const;
extern const TrialMiniFormatter trialMiniFormatters[];

void animateScroll(TransitiveObj *obj);
Item *createTrialCarModel(SelectionWidgets *widgets, const char *code);
void initTrialColorBar(SelectionWidgets *widgets);
void updateTrialCarColor(SelectionWidgets *widgets, int player);
void shiftScrollTarget(ScrollTarget *target, int page);
void jumpScrollTarget(ScrollTarget *target, int page);

static inline const char *trialPageManager(const SelectionWidgets *widgets) {
    return reinterpret_cast<const char *>(widgets) + 0x2e4;
}

static inline const void *trialDocArg(const SelectionWidgets *widgets) {
    return *reinterpret_cast<const void *const *>(trialPageManager(widgets) + 0x1dc);
}

static inline Object *trialLayerParent(const SelectionWidgets *widgets) {
    int layer = *reinterpret_cast<const int *>(trialPageManager(widgets) + 0xae4);
    Object *const *layers = reinterpret_cast<Object *const *>(reinterpret_cast<const char *>(widgets) + 0xdcc);
    return layers[layer];
}

static inline ShowRoomCar *trialShowRoomCar(SelectionWidgets *widgets) {
    return reinterpret_cast<ShowRoomCar *>(reinterpret_cast<char *>(widgets) + 0xe50);
}

static inline short trialCarWeight(const ShowRoomCar *car) {
    return *reinterpret_cast<const short *>(reinterpret_cast<const char *>(car) + 0x2a);
}

static inline int trialCourseIndex(const SelectionWidgets *widgets) {
    return *reinterpret_cast<const int *>(reinterpret_cast<const char *>(widgets) + 0x38f4);
}

static inline ScrollRange &trialCourseRange(SelectionWidgets *widgets) {
    return *reinterpret_cast<ScrollRange *>(reinterpret_cast<char *>(widgets) + 0x38f4);
}

void TimeTrialResources::miniName(char *name, int event) const {
    pdistd::sprintf(name, "tt%02d_mini", event + 1);
}

void TimeTrialDocOwner::createTimeTrialDoc() {
    Object *parent = page.getRoot();
    char buf[64];
    pdistd::sprintf(buf, "tt%02d_doc", selection + 1);
    docItem = new Item(buf, page.getResources());
    reinterpret_cast<ScrollArrows *>(this)->attach(*reinterpret_cast<ScrollMotion *>(docItem), target);
    reinterpret_cast<Object *>(docItem)->attachTo(parent);
    arrow = new Item("arrow", page.getResources());
    reinterpret_cast<ScrollArrows *>(this)->attach(*reinterpret_cast<ScrollMotion *>(arrow), target);
    reinterpret_cast<Object *>(arrow)->attachTo(parent);
}

void SelectionWidgets::createTimeTrialSpecs() {
    const void *doc = trialDocArg(this);
    Object *parent = trialLayerParent(this);
    char buf[64];
    int rpm;

    trialPanels[1] = new Item("power", doc);
    attach(*reinterpret_cast<ScrollMotion *>(trialPanels[1]), carPanel);
    trialPanels[1]->attachTo(parent);

    trialPanels[2] = new Item("power_value", doc);
    attach(*reinterpret_cast<ScrollMotion *>(trialPanels[2]), carPanel);
    ShowRoomCar *car = trialShowRoomCar(this);
    int power = car->peakPower(&rpm, 0x7073, 1);
    pdistd::sprintf(buf, "%d %s", power, raceUnits.powerLabel());
    trialPanels[2]->setText(buf);
    trialPanels[2]->attachTo(parent);

    trialPanels[3] = new Item("weight", doc);
    attach(*reinterpret_cast<ScrollMotion *>(trialPanels[3]), carPanel);
    trialPanels[3]->attachTo(parent);

    trialPanels[4] = new Item("weight_value", doc);
    attach(*reinterpret_cast<ScrollMotion *>(trialPanels[4]), carPanel);
    pdistd::sprintf(buf, "%d %s", trialCarWeight(car), "KG");
    trialPanels[4]->setText(buf);
    trialPanels[4]->attachTo(parent);

    trialPanels[5] = new Item("tire", doc);
    attach(*reinterpret_cast<ScrollMotion *>(trialPanels[5]), carPanel);
    trialPanels[5]->attachTo(parent);

    trialPanels[6] = new Item("tire01", doc);
    attach(*reinterpret_cast<ScrollMotion *>(trialPanels[6]), carPanel);
}

void SelectionWidgets::createTimeTrialRecords() {
    const void *doc = trialDocArg(this);
    Object *parent = trialLayerParent(this);
    TrialRecordSet *records = reinterpret_cast<TrialRecordSet *>(&gt2k_game::getGameStatus()->compulsoryRecords);
    char buf[64];

    trialPanels[7] = new Item("record", doc);
    attach(*reinterpret_cast<ScrollMotion *>(trialPanels[7]), carPanel);
    trialPanels[7]->attachTo(parent);

    trialPanels[8] = new Item("first", doc);
    attach(*reinterpret_cast<ScrollMotion *>(trialPanels[8]), carPanel);
    trialPanels[8]->attachTo(parent);

    trialPanels[9] = new Item("first_time", doc);
    unsigned int t = records->getTime(trialCourseIndex(this), 0);
    if (t == 0) {
        trialPanels[9]->setText("--:--:--");
    } else {
        formatResultTime(buf, t);
        trialPanels[9]->setText(buf);
    }
    attach(*reinterpret_cast<ScrollMotion *>(trialPanels[9]), carPanel);
    trialPanels[9]->attachTo(parent);

    trialPanels[10] = new Item("second", doc);
    attach(*reinterpret_cast<ScrollMotion *>(trialPanels[10]), carPanel);
    trialPanels[10]->attachTo(parent);

    trialPanels[11] = new Item("second_time", doc);
    t = records->getTime(trialCourseIndex(this), 1);
    if (t == 0) {
        trialPanels[11]->setText("--:--:--");
    } else {
        formatResultTime(buf, t);
        trialPanels[11]->setText(buf);
    }
    attach(*reinterpret_cast<ScrollMotion *>(trialPanels[11]), carPanel);
    trialPanels[11]->attachTo(parent);

    trialPanels[12] = new Item("third", doc);
    attach(*reinterpret_cast<ScrollMotion *>(trialPanels[12]), carPanel);
    trialPanels[12]->attachTo(parent);

    trialPanels[13] = new Item("third_time", doc);
    t = records->getTime(trialCourseIndex(this), 2);
    if (t == 0) {
        trialPanels[13]->setText("--:--:--");
    } else {
        formatResultTime(buf, t);
        trialPanels[13]->setText(buf);
    }
    attach(*reinterpret_cast<ScrollMotion *>(trialPanels[13]), carPanel);
    trialPanels[13]->attachTo(parent);
}

void SelectionWidgets::updateTimeTrial() {
    const char *carKey = reinterpret_cast<ArcadeLabels *>(this)->carKey(0, -1);
    const void *doc = trialDocArg(this);
    Object *parent = trialLayerParent(this);
    selectCarPreviewCode(trialShowRoomCar(this), carKey);
    carPanels[1]->markDead();
    carPanels[1] = createTrialCarModel(this, carKey);
    carPanels[1]->attachTo(parent);

    shiftScrollTarget(carPanel, trialCourseIndex(this));
    animateScroll(reinterpret_cast<TransitiveObj *>(controls[1]));

    char buf[64];
    pdistd::sprintf(buf, "tt%02d_logo", trialCourseIndex(this) + 1);
    controls[1] = new Item(buf, doc);
    attach(*reinterpret_cast<ScrollMotion *>(controls[1]), carPanel);
    controls[1]->attachTo(parent);

    animateScroll(reinterpret_cast<TransitiveObj *>(controls[2]));
    animateScroll(reinterpret_cast<TransitiveObj *>(controls[0]));
    reinterpret_cast<TimeTrialDocOwner *>(this)->createTimeTrialDoc();

    animateScroll(reinterpret_cast<TransitiveObj *>(trialPanels[1]));
    animateScroll(reinterpret_cast<TransitiveObj *>(trialPanels[2]));
    animateScroll(reinterpret_cast<TransitiveObj *>(trialPanels[3]));
    animateScroll(reinterpret_cast<TransitiveObj *>(trialPanels[4]));
    animateScroll(reinterpret_cast<TransitiveObj *>(trialPanels[5]));
    animateScroll(reinterpret_cast<TransitiveObj *>(trialPanels[6]));
    createTimeTrialSpecs();

    animateScroll(reinterpret_cast<TransitiveObj *>(trialPanels[7]));
    animateScroll(reinterpret_cast<TransitiveObj *>(trialPanels[8]));
    animateScroll(reinterpret_cast<TransitiveObj *>(trialPanels[9]));
    animateScroll(reinterpret_cast<TransitiveObj *>(trialPanels[10]));
    animateScroll(reinterpret_cast<TransitiveObj *>(trialPanels[11]));
    animateScroll(reinterpret_cast<TransitiveObj *>(trialPanels[12]));
    animateScroll(reinterpret_cast<TransitiveObj *>(trialPanels[13]));
    createTimeTrialRecords();

    pdistd::sprintf(buf, "tt%02d_bg", trialCourseIndex(this) + 1);
    Item *oldBg = trialPanels[0];
    trialPanels[0] = new Item(buf, doc);
    trialPanels[0]->attachTo(parent);
    oldBg->markDead();

    update(trialCourseRange(this));
    updateTrialCarColor(this, 0);
}

static char kTrialCarStorage[8] __asm__("kTrialCarStorage.trial_panel_widgets") __attribute__((aligned(8), section(".sdata"))) = "car";
extern const char kTrialCarName[] __asm__("kTrialCarStorage.trial_panel_widgets");
const TrialMiniFormatter trialMiniFormatters[] = {
    &TimeTrialResources::miniName,
};

void DriverPage::createTrial() {
    ArcadeLabels *labels = reinterpret_cast<ArcadeLabels *>(this);
    SelectionWidgets *widgets = reinterpret_cast<SelectionWidgets *>(this);
    TimeTrialDocOwner *docs = reinterpret_cast<TimeTrialDocOwner *>(this);
    car.setRange(0, labels->carCount(0));
    car.setValue(0);
    car.setClamp(ClampIndex);
    const char *key = labels->carKey(0, -1);
    selectCarPreviewCode(preview, key);
    PageResources *resources = page.getResources();
    Object *parent = page.getRoot();
    color.setRange(0, 1);
    color.setValue(0);

    bar = new TrialCrossBar(0);
    reinterpret_cast<ItemState *>(bar)->setResourceByName("cross_bar", resources);
    bar->m_originX = bar->m_posX.getPosition();
    bar->m_originY = bar->m_posY.getPosition();
    panelY = bar->m_posY.getPosition();
    bar->attachTo(parent);
    jumpScrollTarget(reinterpret_cast<ScrollTarget *>(bar), car.rawValue());

    char name[64];
    pdistd::sprintf(name, "tt%02d_bg", car.rawValue() + 1);
    background = new Item(name, resources);
    background->attachTo(parent);
    docs->createArrowPair(reinterpret_cast<ScrollRange &>(car), resources, parent);
    host = new Item(kTrialCarName, resources);
    host->m_visible = 0;
    host->attachTo(parent);
    model = createTrialCarModel(widgets, key);
    model->attachTo(parent);
    pdistd::sprintf(name, "tt%02d_logo", car.rawValue() + 1);
    logo = new Item(name, resources);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(logo), reinterpret_cast<ScrollTarget *>(bar));
    logo->attachTo(parent);
    docs->createTimeTrialDoc();
    widgets->createTimeTrialSpecs();
    widgets->createTimeTrialRecords();
    cursor = createTrialMiniCursor(reinterpret_cast<SelectionCursorHost *>(this), "mini_cars", car,
                                   reinterpret_cast<const MiniFormatter &>(trialMiniFormatters[0]), 0);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(cursor), reinterpret_cast<ScrollTarget *>(bar));
    cursor->attachTo(parent);
    initTrialColorBar(widgets);

    autoOff = new Item("auto_no", resources);
    autoOff->m_posX.setPosition(220.0f);
    autoOff->m_posY.setPosition(pageOffset(1));
    autoOff->m_anchor = bar;
    autoOff->m_anchorAxes = 2;
    autoOff->attachTo(parent);
    autoOn = new Item("auto_yes", resources);
    autoOn->m_posX.setPosition(220.0f);
    autoOn->m_posY.setPosition(pageOffset(1));
    autoOn->m_anchor = bar;
    autoOn->m_anchorAxes = 2;
    autoOn->attachTo(parent);
    manualOff = new Item("manu_no", resources);
    manualOff->m_posX.setPosition(420.0f);
    manualOff->m_posY.setPosition(pageOffset(1));
    manualOff->m_anchor = bar;
    manualOff->m_anchorAxes = 2;
    manualOff->attachTo(parent);
    manualOn = new Item("manu_yes", resources);
    manualOn->m_posX.setPosition(420.0f);
    manualOn->m_posY.setPosition(pageOffset(1));
    manualOn->m_anchor = bar;
    manualOn->m_anchorAxes = 2;
    manualOn->attachTo(parent);
    reinterpret_cast<DrivingOptions *>(this)->updateTransmission();
}

void SelectionWidgets::clearTimeTrial() {
    carPanel = 0;
    carPanels[0] = 0;
    carPanels[1] = 0;
    trialPanels[0] = 0;
    clear();
    carPanels[2] = 0;
    controls[1] = 0;
    controls[0] = 0;
    trialPanels[1] = 0;
    trialPanels[2] = 0;
    trialPanels[3] = 0;
    trialPanels[4] = 0;
    trialPanels[5] = 0;
    trialPanels[6] = 0;
    trialPanels[7] = 0;
    trialPanels[8] = 0;
    trialPanels[9] = 0;
    trialPanels[10] = 0;
    trialPanels[11] = 0;
    trialPanels[12] = 0;
    trialPanels[13] = 0;
    controls[2] = 0;
    indicators.autoOff = 0;
    indicators.autoOn = 0;
    indicators.manualOff = 0;
    indicators.manualOn = 0;
}

int DriverSelectPages::selectTrialCar(int result) {
    widgets()->positionCarPanel(0);
    int locked = entryMode == 6;
    do {
        SmartIndexT<int> *cursor = &trialCar;
        if (keys()->left || keys()->right) {
            int moved = 0;
            if (keys()->left)
                moved = cursor->move(-1);
            else if (keys()->right)
                moved = cursor->move(1);
            if (moved) {
                playMenuSe(10);
                widgets()->updateTimeTrial();
            } else {
                playMenuSe(4);
            }
        } else if (keys()->confirm || keys()->cancel) {
            if (keys()->confirm) {
                playMenuSe(5);
                result = 1;
                break;
            } else if (keys()->cancel) {
                if (!locked) {
                    playMenuSe(1);
                    result = 0;
                    break;
                }
            }
        }
        onUpdate();
    } while (!m_idleExpired);
    return result;
}

int ArcadeControl::selectTrial(int result) {
    RecordsNavigation *page = reinterpret_cast<RecordsNavigation *>(prefix + 0x2e4);
    ScrollLoopControl *scroll = reinterpret_cast<ScrollLoopControl *>(this);
    DriverPage *driver = reinterpret_cast<DriverPage *>(this);
    DriverSelectPages *options = reinterpret_cast<DriverSelectPages *>(this);
    ArcadeOverlayOwner *overlay = reinterpret_cast<ArcadeOverlayOwner *>(this);
    int done = 0;
    int step = 1;
    page->open("ar/select_compulsory", 0);
    page->enter(0);
    g_mpegSurface.setPaused(1);
    createAsyncLoadBuffer(0);
    driver->createTrial();
    scroll->animateScrollTarget();
    setPageMode(10);
    do {
        switch (step) {
        case 0:
            result = 0;
            done = 1;
            break;
        case 1:
            result = options->selectTrialCar(result);
            step = result ? 2 : 0;
            break;
        case 2:
            playArcadeCarPanelExit(this);
            if (result) overlay->showOverlay();
            result = options->selectTransmission(result);
            if (!result) {
                step = 1;
                playArcadeCarPanelEnter(this);
                overlay->hideOverlay();
            } else step = 3;
            break;
        case 3:
            result = 1;
            done = 1;
            break;
        }
        options->onUpdate();
        if (driver->expired) break;
    } while (!done);
    scroll->runScrollLoop();
    reinterpret_cast<SelectionWidgets *>(this)->clearTimeTrial();
    releaseAsyncLoadBuffer();
    page->finish();
    // The later releases change page mode before resuming the movie surface.
    if (!GT3_DUAL_MPEG_RPC) g_mpegSurface.setPaused(0);
    setPageMode(2);
    if (GT3_DUAL_MPEG_RPC) g_mpegSurface.setPaused(0);
    return result;
}

} // namespace gt2k_menu
