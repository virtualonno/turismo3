#define IPIC_CONTROL_SUPPRESS_VTABLE
#include <new>
#include "core/garage/grouped_records.h"
#include "core/garage/record_data.h"
#include "core/garage/status_slots.h"
#include "core/garage/tuning_garage.h"
#include "core/menu/arcade_control.h"
#include "core/menu/arcade_destination.h"
#include "core/menu/control_base.h"
#include "core/menu/game_status_owner.h"
#include "core/menu/ipic_control.h"
#include "core/menu/menu_se.h"
#include "core/menu/mpeg_surface.h"
#include "core/menu/page_movies.h"
#include "core/menu/named_entry.h"
#include "core/menu/object.h"
#include "core/menu/page_manager.h"
#include "core/garage/game_status_view.h"
#include "core/menu/render_base.h"
#include "core/menu/smart_index.h"
#include "core/race/race_database.h"
#include "core/system/database_io.h"
#include "core/system/heap_operations.h"
#include "core/system/pdistd_heap.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"
#include "core/system/rtti_runtime.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"

void *currentMenuHeapAddress();
extern bool portPendingCount;
extern int portReadyCount;
extern int raceCategoryType(RaceDatabaseView *db, unsigned long key);
extern gt2k_menu::PageCallback arcadeButtonFactories[];
void *savedGarageCarAt(unsigned status, int index);
struct RiddenCarCell;
void updateRiddenCar(TuningGarage *, RiddenCarCell *) __asm__("updateRiddenCar__FP12TuningGarageUx");
void copyRiddenEntry(TuningGarage *garage, const GarageCarEntry *entry);

extern "C" {
void copyFirstStatusSlot(void *, const StatusSlot *) __asm__("copyFirst__15StatusSlotOwnerPC10StatusSlot");
void updateControl(void *ptr);
int selectCar__Q29gt2k_menu13ArcadeControli(void *self, int initial);
void *rtti_tf_ControlBase() __asm__("__tfQ29gt2k_menu11ControlBase");
extern int rtti_ti_ControlBase[2] __asm__("__tiQ29gt2k_menu11ControlBase");
extern int smartIndexIntType[2] __asm__("__tiQ29gt2k_menut11SmartIndexT1Zi");
}

namespace gameAudio {
void loadStreamBuffer();
void releaseStreamBuffer();
void stopPlayback();
}

namespace gt2k_menu {

extern template class SmartIndexT<int>;

extern MpegSurface g_mpegSurface;

extern NamedTable<EndingTest> g_endingTestTables[];
extern NamedEntry<EndingMessage> g_endingMessages[];

extern PageRecord arcadePageRecords[];
extern const int arcadePageRecordCount;
extern const int arcadePageCallbackCount;
extern PageEvent arcadePageEvents[];
extern const int arcadePageEventCount;
extern const int arcadePageActionCount;
extern const int arcadePageBindingCount;
extern PageFactory arcadePageFactories[];
extern const int arcadePageFactoryCount;
extern int localPortReady;

int loadControlPage(void *ptr, const void *file);
extern void unloadControlPage(void *ptr);

IpicControl::IpicControl(ArcadeArgs *args)
    : m_pages(this), m_args(args), m_course(this), m_firstCar(this, false), IPIC_SECOND_CAR_INIT(this),
      m_mode(NoArcadeMode), m_level(EasyLevel), m_scrollTarget(0),
      m_listPanel(0), m_previous(0), m_next(0),
      m_arrow(0), m_logo(0), m_document(0), m_pictureItem(0),
      m_modeHeader(0), m_courseHeader(0), m_classHeader(0) {
    m_modeHeaderIds[0] = 0;
    m_modeHeaderIds[1] = 0;
    m_modeHeaderIds[2] = 0;
    m_modeHeaderIds[3] = 0;
    m_courseHeaderIds[0] = 0;
    m_courseHeaderIds[1] = 0;
    m_courseHeaderIds[2] = 0;
    m_courseHeaderIds[3] = 0;
    m_courseHeaderIds[4] = 0;
    m_courseHeaderIds[5] = 0;
    m_classHeaderIds[0] = 0;
    m_classHeaderIds[1] = 0;
    m_classHeaderIds[2] = 0;
    m_classHeaderIds[3] = 0;
    m_classHeaderIds[4] = 0;
    m_classHeaderIds[5] = 0;
    m_classHeaderIds[6] = 0;

    m_courseMovie = 0;
    m_courseBar = 0;
    m_courseCursor = 0;
    m_lengthLabel = 0;
    m_map = 0;
    m_length = 0;
    m_area = 0;
    m_surface = 0;
    m_classMovie = 0;
    m_classBar = 0;
    m_classCursor = 0;

    m_carBar = 0;
    m_carPanelY = 0.0f;
    m_firstHost = 0;
    m_firstModel = 0;
    m_firstCursor = 0;
    m_firstLabel = 0;
    m_firstColors = 0;
    m_firstChip = 0;
    m_firstDrive = 0;
    m_colorName = 0;
    m_firstPowerLabel = 0;
    m_firstTorqueLabel = 0;
    m_firstHandlingLabel = 0;
    m_firstSpeedLabel = 0;
    m_firstAccelerationLabel = 0;
    m_firstHandlingGauge = 0;
    m_firstSpeedGauge = 0;
    m_firstAccelerationGauge = 0;
    m_previewEffect = 0;
    m_firstIndicators.autoOff = 0;
    m_firstIndicators.autoOn = 0;
    m_firstIndicators.manualOff = 0;
    m_firstIndicators.manualOn = 0;
    m_firstIndicators.driftOff = 0;
    m_firstIndicators.driftOn = 0;
    m_firstIndicators.racingOff = 0;
    m_firstIndicators.racingOn = 0;
    m_overlay = 0;

    m_secondPanel = 0;
    m_secondHost = 0;
    m_secondModel = 0;
    m_secondCursor = 0;
    m_secondLabel = 0;
    m_secondColors = 0;
    m_secondChip = 0;
    m_secondDrive = 0;
    m_secondPowerLabel = 0;
    m_secondTorqueLabel = 0;
    m_secondHandlingLabel = 0;
    m_secondSpeedLabel = 0;
    m_secondAccelerationLabel = 0;
    m_secondHandlingGauge = 0;
    m_secondSpeedGauge = 0;
    m_secondAccelerationGauge = 0;
    m_secondIndicators.autoOff = 0;
    m_secondIndicators.autoOn = 0;
    m_secondIndicators.manualOff = 0;
    m_secondIndicators.manualOn = 0;
    m_secondIndicators.driftOff = 0;
    m_secondIndicators.driftOn = 0;
    m_secondIndicators.racingOff = 0;
    m_secondIndicators.racingOn = 0;

    m_trialPanels[0] = 0;
    m_trialPanels[1] = 0;
    m_trialPanels[2] = 0;
    m_trialPanels[3] = 0;
    m_trialPanels[4] = 0;
    m_trialPanels[5] = 0;
    m_trialPanels[6] = 0;
    m_trialPanels[7] = 0;
    m_trialPanels[8] = 0;
    m_trialPanels[9] = 0;
    m_trialPanels[10] = 0;
    m_trialPanels[11] = 0;
    m_trialPanels[12] = 0;
    m_trialPanels[13] = 0;
    m_previewOnly = 0;
}

IpicControl::~IpicControl() {}

struct ArcadeUpdate {
    void updatePage();
};

void ArcadeUpdate::updatePage() {
    IpicControl *control = reinterpret_cast<IpicControl *>(this);
    if (control->m_mode == LinkMode && portPendingCount)
        control->markIdleExpired();
    control->handlePauseCombo(&control->m_render);
    control->ControlBase::onUpdate();
}

void ArcadeControl::loadResources() {
    *reinterpret_cast<void **>(setup + 0x64) = pdistdAllocatorAllocate(currentMenuHeapAddress(), 0xa8000, 64);
    *reinterpret_cast<void **>(setup + 0x68) = pdistdAllocatorAllocate(currentMenuHeapAddress(), 0xa8000, 64);
    loadControlPage(prefix + 0x2e4, "menu/arcade.mbl");
    gameAudio::loadStreamBuffer();
#if GT3_DUAL_MPEG_RPC
    movieArchive = readDatabaseFile("stream/course.ipic", 0, 0, 1, &databaseIoContext);
#endif
}

void ArcadeControl::releaseResources() {
#if GT3_DUAL_MPEG_RPC
    pdistd::free(const_cast<void *>(movieArchive));
    movieArchive = 0;
#endif
    gameAudio::releaseStreamBuffer();
    unloadControlPage(prefix + 0x2e4);
    void **texA = reinterpret_cast<void **>(setup + 0x64);
    void **texB = reinterpret_cast<void **>(setup + 0x68);
    pdistdAllocatorFree(currentMenuHeapAddress(), *texB);
    *texB = 0;
    pdistdAllocatorFree(currentMenuHeapAddress(), *texA);
    *texA = 0;
}

static inline StatusSlots *arcadeSlots() {
    return reinterpret_cast<StatusSlots *>(reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x307c8);
}

void ArcadeControl::prepareMenu() {
    reinterpret_cast<ControlBase *>(this)->registerControllers();
    g_mpegSurface.open(640, VideoHeight);
    g_mpegSurface.preload(modeMovie[CarPageMovie].name);
    int lastMode = arcadeSlots()->arcadeMode;
    if (lastMode >= 0) {
        mode = lastMode;
    } else {
        mode = 0;
    }
    PageManager *pages = reinterpret_cast<PageManager *>(prefix + 0x2e4);
    RenderBase *render = reinterpret_cast<RenderBase *>(prefix + 0x28c);
    RootObject *root = render->getRoot();
    pages->reset(root, 0);
    pages->keepMusic = 1;
    pages->setRecordsInline(arcadePageRecords, arcadePageRecordCount, reinterpret_cast<int>(this));
    pages->setEventsInline(arcadePageEvents, arcadePageEventCount, this);
    pages->setCallbacksInline(arcadeButtonFactories, arcadePageCallbackCount, this);
    pages->setFactoriesInline(arcadePageFactories, arcadePageFactoryCount, this);
    pages->setBindingsInline(reinterpret_cast<PageBinding *>(g_endingTestTables), arcadePageBindingCount, this);
    pages->setActionsInline(reinterpret_cast<PageAction *>(g_endingMessages), arcadePageActionCount, this);
    render->initRoot();
    render->m_clearArg = false;
    render->m_clearMode = true;

    IpicControl *ipic = reinterpret_cast<IpicControl *>(this);
    ipic->m_course.setRange(0, 1);
    ipic->m_course.setValue(0);
    ipic->m_course.setClamp(ClampIndex);
    ipic->m_firstClass.setRange(0, 1);
    ipic->m_firstClass.setValue(0);
    ipic->m_firstClass.setClamp(ClampIndex);
    ipic->m_firstCar.setRange(0, 1);
    ipic->m_firstCar.setValue(0);
    ipic->m_firstColor.setRange(0, 1);
    ipic->m_firstColor.setValue(0);
    ipic->m_firstColor.setClamp(ClampIndex);
    ipic->m_firstHandling.setRange(0, 2);
    ipic->m_firstHandling.setValue(0);
    ipic->m_firstHandling.setClamp(ClampIndex);
    ipic->m_firstTransmission.setRange(0, 2);
    ipic->m_firstTransmission.setValue(0);
    ipic->m_firstTransmission.setClamp(ClampIndex);
    ipic->m_firstTires.setRange(0, 2);
    ipic->m_firstTires.setValue(0);
    ipic->m_firstTires.setClamp(ClampIndex);
    ipic->m_secondClass.setRange(0, 1);
    ipic->m_secondClass.setValue(0);
    ipic->m_secondClass.setClamp(ClampIndex);
    ipic->m_secondCar.setRange(0, 1);
    ipic->m_secondCar.setValue(0);
    ipic->m_secondColor.setRange(0, 1);
    ipic->m_secondColor.setValue(0);
    ipic->m_secondColor.setClamp(ClampIndex);
    ipic->m_secondHandling.setRange(0, 2);
    ipic->m_secondHandling.setValue(0);
    ipic->m_secondHandling.setClamp(ClampIndex);
    ipic->m_secondTransmission.setRange(0, 2);
    ipic->m_secondTransmission.setValue(0);
    ipic->m_secondTransmission.setClamp(ClampIndex);
    ipic->m_secondTires.setRange(0, 2);
    ipic->m_secondTires.setValue(0);
    ipic->m_secondTires.setClamp(ClampIndex);

    *reinterpret_cast<Rectangle **>(menuState) = new Rectangle;
    Rectangle *target = *reinterpret_cast<Rectangle **>(menuState);
    target->m_posX.setPosition(-10.0f);
    target->m_posY.setPosition(-10.0f);
    target->m_transitiveFlag |= 1;
    target->setPriority(99.5f);
    target->m_scaleX = 0.0f;
    target->m_scaleY = 0.0f;
    target->attachTo(root);
}

int ArcadeControl::modeButton() const {
    int button = 0;
    switch (mode) {
    case 0: button = 1; break; // Single race
    case 1: button = 2; break; // Compulsory
    case 2: button = 3; break; // Time attack
    case 3: button = 4; break; // Two player
    case 6: button = 5; break; // i.LINK
    case 7: break;
    }
    return button;
}

int ArcadeControl::isCategoryTwo() const {
    CourseDatabase *db = getCourseDatabase();
    int sel = course;
    int key = reinterpret_cast<const GroupedRecords *>(db)->compactKey(
        sel, reinterpret_cast<int>(modeName()));
    RaceDataBase race;
    int cat = raceCategoryType(race.view(), carDatabaseKey(reinterpret_cast<const char *>(key)));
    return (cat == 2);
}

struct ArcadeSelection {
    const StatusSlot *car;
    const char *course, *race;
    int reserved;
    int color, handling, transmission, tires;
    int options, mode;
    const StatusSlot *secondCar;
    int secondColor, secondHandling, secondTransmission, secondTires;
};

static inline GroupedRecords *arcadeRecords() {
    return reinterpret_cast<GroupedRecords *>(getCourseDatabase());
}

static inline const GarageCarEntry *guestCar(const int &index) {
    return static_cast<GarageCarEntry *>(savedGarageCarAt(
        reinterpret_cast<unsigned>(gt2k_game::getGameStatusOwner()->get()), index));
}

static inline StatusSlot *homeCar(const int &index) {
    return static_cast<StatusSlot *>(savedGarageCarAt(reinterpret_cast<unsigned>(gt2k_game::getGameStatus()), index));
}

void ArcadeControl::finishSelection(int result) {
    if (result && mode != 5 && mode != 4) {
        const char *classKey = playerClassName(0);
        const StatusSlot *car = 0;
        if (classKey)
            car = reinterpret_cast<const StatusSlot *>(arcadeRecords()->wideKey(firstCar, reinterpret_cast<int>(classKey)));
        const char *track = 0;
        if (mode != 1) {
            GroupedRecords *records = arcadeRecords();
            int index = course;
            track = reinterpret_cast<const char *>(records->compactKey(index, reinterpret_cast<int>(modeName())));
        }
        if (static_cast<unsigned>(mode) < 4) {
            if (firstClass == 5) {
                StatusSlot *slot = homeCar(firstCar);
                updateRiddenCar(getGarage(), reinterpret_cast<RiddenCarCell *>(slot));
            } else if (firstClass == 6) {
                const GarageCarEntry *slot = guestCar(firstCar);
                copyRiddenEntry(getGarage(), slot);
            } else {
                copyFirstStatusSlot(gt2k_game::getGameStatus(), car);
            }
        }

        const char *race = raceCode();
        SmartIndexT<int> *options = reinterpret_cast<SmartIndexT<int> *>(&firstColor);
        int handling = options[1].rawValue() == 1;
        int transmission = options[2].rawValue() == 1;
        int tires = options[3].rawValue() == 0;
        int color = firstColor;
        int button = modeButton();
        ArcadeSelection *out = selection;
        out->mode = button;
        out->car = car;
        out->color = color;
        out->handling = handling;
        out->transmission = transmission;
        out->tires = tires;
        out->course = track;
        out->race = race;
        arcadeSlots()->setName(race);

        if (mode == 3) {
            const char *secondKey = playerClassName(2);
            const StatusSlot *other = 0;
            if (secondKey)
                other = reinterpret_cast<const StatusSlot *>(arcadeRecords()->wideKey(secondCar, reinterpret_cast<int>(secondKey)));
            if (secondClass == 5) {
                StatusSlot *slot = homeCar(secondCar);
                arcadeSlots()->attach(slot, 0);
            } else if (secondClass == 6) {
                const GarageCarEntry *slot = guestCar(secondCar);
                arcadeSlots()->copyEntry(slot, 0);
            } else {
                arcadeSlots()->copy(other, 0);
            }
            SmartIndexT<int> *second = reinterpret_cast<SmartIndexT<int> *>(&secondColor);
            int handling = second[1].rawValue() == 1;
            int transmission = second[2].rawValue() == 1;
            int tires = second[3].rawValue() == 0;
            int color = secondColor;
            ArcadeSelection *secondOut = selection;
            secondOut->secondCar = other;
            secondOut->secondColor = color;
            secondOut->secondHandling = handling;
            secondOut->secondTransmission = transmission;
            secondOut->secondTires = tires;
        }
    }
    arcadeSlots()->arcadeMode = mode;
    updateControl(prefix + 740);
    reinterpret_cast<RenderBase *>(prefix + 652)->termRoot();
    gameAudio::stopPlayback();
    g_mpegSurface.stopMovie();
    g_mpegSurface.freePreload();
    g_mpegSurface.close();
    reinterpret_cast<ControlBase *>(this)->unregisterControllers();
    setPageMode(2);
}

} // namespace gt2k_menu

// The two garage entries have resources but no corresponding class key.
const char *arcadeModeKeys[7] = {
    "SINGLE_RACE", "COMPULSORY", "TIME_ATTACK", "TWO_PLAYER", "GOODIES",
    "LOAD_GUEST_GARAGE", "I_LINK",
};
const char *arcadeClassKeys[9] = {
    "CLASS_C", "CLASS_B", "CLASS_A", "CLASS_S", "CLASS_DIRT", 0, 0, "CLASS_COMPULSORY",
    "CLASS_PREVIEW",
};
const char *arcadeClassResources[9] = {
    "class_c", "class_b", "class_a", "class_s", "class_dirt", "home_garage", "guest_garage",
    "class_compulsory", "class_preview",
};

namespace gt2k_menu {

const char *ArcadeControl::modeName() const {
    return arcadeModeKeys[mode];
}

const char *ArcadeControl::className(int selection) {
    return arcadeClassKeys[selection];
}

const char *ArcadeControl::playerClassResource(int player) const {
    return classResource(player != 2 ? firstClass : secondClass);
}

const char *ArcadeControl::classResource(int selection) const {
    return arcadeClassResources[selection];
}

const char *ArcadeControl::playerClassName(int player) const {
    return className(player != 2 ? firstClass : secondClass);
}

struct ArcadeIdleState {
    char input[620];
    int frames, expired;
};

int runArcadeLoop(unsigned char *control) {
    IpicControl *ipic = reinterpret_cast<IpicControl *>(control);
    ArcadeIdleState *idle = reinterpret_cast<ArcadeIdleState *>(control);
    int done = 0;
    int result = 1;
    ipic->m_mode = SingleRaceMode;
    ipic->m_level = EasyLevel;
    int state = 5;
    do {
        if (state == 5) {
            result = selectCar__Q29gt2k_menu13ArcadeControli(control, result);
            done = 1;
        }
        if (idle->expired != 0) {
            idle->frames = 0;
            result = 0;
            idle->expired = 0;
            done = 1;
        }
    } while (!done);
    return result;
}

static bool connectOnEntry = true;

int ArcadeControl::prepareEntry() {
    mode = 6;
    selectionMode = 0;
    if (connectOnEntry) {
        connect(1);
        connectOnEntry = false;
    }
    int step = portReadyCount ? Wait : Course;
    int done = 0;
    int result = 1;
    do {
        switch (step) {
        case Course:
            result = selectCourse(result);
            step = Cars;
            if (isCategoryTwo())
                reinterpret_cast<SmartIndexT<int> *>(&firstClass)->setValue(4);
            else
                reinterpret_cast<SmartIndexT<int> *>(&firstClass)->setValue(2);
            break;
        case Cars:
            result = selectCar(result);
            step = Wait;
            break;
        case Wait:
            result = waitForRace(result);
            done = 1;
            break;
        }
    } while (!done);
    return result;
}

int ArcadeControl::runSingleRace() {
    int done = 0;
    int step = Level;
    int result = 1;
    reinterpret_cast<SmartIndexT<int> *>(&firstClass)->setRange(0, 6);
    do {
        switch (step) {
        case Level:
            result = selectLevel(result);
            if (!result) done = 1;
            else step = Course;
            break;
        case Course:
            result = selectCourse(result);
            step = !result ? Level : Class;
            break;
        case Class:
            result = selectClass(result);
            step = !result ? Course : Cars;
            break;
        case Cars:
            result = selectCar(result);
            if (!result) step = Class;
            else done = 1;
            break;
        }
    } while (!done);
    return result;
}

int ArcadeControl::runCompulsory() {
    int step = Trial;
    playMenuSe(14, 0, 1);
    int done = 0;
    int result = 1;
    reinterpret_cast<SmartIndexT<int> *>(&firstClass)->setRange(7, 8);
    reinterpret_cast<SmartIndexT<int> *>(&firstClass)->setValue(7);
    reinterpret_cast<SmartIndexT<int> *>(firstState + 0x14)->setValue(0);
    do {
        if (step == Trial) {
            result = selectTrial(result);
            done = 1;
        }
    } while (!done);
    return result;
}

int ArcadeControl::runTimeAttack() {
    int done = 0;
    int step = Course;
    int result = 1;
    playMenuSe(3, 0, 1);
    reinterpret_cast<SmartIndexT<int> *>(&firstClass)->setRange(0, 6);
    do {
        switch (step) {
        case Course:
            result = selectCourse(result);
            if (!result) done = 1;
            else step = Class;
            break;
        case Class:
            result = selectClass(result);
            step = !result ? Course : Cars;
            break;
        case Cars:
            result = selectCar(result);
            if (!result) step = Class;
            else done = 1;
            break;
        }
    } while (!done);
    return result;
}

int ArcadeControl::runTwoPlayer() {
    int done = 0;
    int step = Course;
    int result = 1;
    playMenuSe(1, 0, 1);
    reinterpret_cast<SmartIndexT<int> *>(&firstClass)->setRange(0, 7);
    reinterpret_cast<SmartIndexT<int> *>(&secondClass)->setRange(0, 7);
    do {
        switch (step) {
        case Course:
            result = selectCourse(result);
            if (!result) done = 1;
            else step = Cars;
            break;
        case Cars:
            result = selectTwoCars(result);
            if (!result) step = Course;
            else done = 1;
            break;
        }
    } while (!done);
    return result;
}

int ArcadeControl::runLink(int resume) {
    int done = 0;
    int result = 1;
    int step;
    if (!resume) step = Link;
    else {
        portReadyCount = localPortReady;
        step = portReadyCount ? Wait : Course;
    }
    selectionMode = 0;
    reinterpret_cast<SmartIndexT<int> *>(&firstClass)->setValue(2);
    GroupedRecords *records = reinterpret_cast<GroupedRecords *>(getCourseDatabase());
    int count = records->compactCount(reinterpret_cast<int>(modeName()));
    reinterpret_cast<SmartIndexT<int> *>(&course)->setRange(0, count);
    reinterpret_cast<SmartIndexT<int> *>(&firstClass)->setRange(0, 5);
    do {
        switch (step) {
        case Link:
            result = connect(result);
            if (!result) {
                done = 1;
                break;
            }
            result = waitForPeers(result);
            if (!result) done = 1;
            else step = portReadyCount ? Wait : Course;
            break;
        case Course:
            result = selectCourse(result);
            step = !result ? Link : Class;
            break;
        case Class:
            result = selectClass(result);
            step = !result ? Course : Cars;
            break;
        case Cars:
            result = selectCar(result);
            step = !result ? Class : Wait;
            break;
        case Wait:
            result = waitForRace(result);
            if (!result) step = Cars;
            else done = 1;
            break;
        }
        if (reinterpret_cast<ArcadeIdleState *>(this)->expired) {
            reinterpret_cast<ArcadeIdleState *>(this)->frames = 0;
            reinterpret_cast<ArcadeIdleState *>(this)->expired = 0;
            result = 1;
            done = 0;
            step = Link;
        }
    } while (!done);
    return result;
}

const char *arcadeClassName(int selection) {
    return ArcadeControl::className(selection);
}

int resumeLink = 0;

struct ArcadeTimeout {
    char input[620];
    int frames, expired, limit;
};

int ArcadeControl::runSelection() {
    int done = 0;
    int result = 1;
    destination()->page = 0;
    do {
        playMenuSe(0, 0, 1);
        if (!resumeLink) result = selectMode(result);
        if (!result) {
            done = 1;
            resumeLink = 0;
        } else {
            reinterpret_cast<ArcadeTimeout *>(this)->expired = 0;
            switch (mode) {
            case 0: result = runSingleRace(); break;
            case 1: result = runCompulsory(); break;
            case 2: result = runTimeAttack(); break;
            case 3: result = runTwoPlayer(); break;
            case 4: result = showGoodies(result); break;
            case 5: destination()->page = 28; break;
            case 6:
                result = runLink(resumeLink);
                if (result) resumeLink = 1;
                break;
            case 7: break;
            }
            if (result) done = 1;
            else resumeLink = 0;
        }
        reinterpret_cast<ControlBase *>(this)->onUpdate();
    } while (!done);
    reinterpret_cast<ControlBase *>(this)->onUpdate();
    return result;
}

int ArcadeControl::run() {
    loadResources();
    prepareMenu();
    int result = runSelection();
    finishSelection(result);
    releaseResources();
    return result;
}

enum { AttractLoopFrames = VideoFrameRate * 60 };

struct AttractLoopInput {
    char state[260];
    int stickLimit;
};

struct AttractLoopHost {
    unsigned char controlPrefix[0x26c];
    int idleFrames;
    bool idleExpired;
    int idleLimit;
    unsigned char controlTail[0x2e4 - 0x278];
    struct AttractPage { char state[2580]; AttractLoopInput *input; } page;

    void begin(AttractPage *page) {
        page->input->stickLimit = 80;
        idleExpired = 0;
        idleLimit = AttractLoopFrames;
        idleFrames = 0;
    }
    static void end(AttractPage *page) { page->input->stickLimit = 64; }
};

int ArcadeControl::runAttract() {
    AttractLoopHost *control = reinterpret_cast<AttractLoopHost *>(this);
    AttractLoopHost::AttractPage *page = &control->page;
    int result = 0;
    loadResources();
    prepareMenu();
    control->begin(page);
    while (!result) {
        if (pushStart(1))
            result = runArcadeLoop(reinterpret_cast<unsigned char *>(this));
        else
            break;
    }
    finishSelection(result);
    releaseResources();
    control->end(page);
    return result;
}

int ArcadeControl::runEntry() {
    loadResources();
    prepareMenu();
    prepareEntry();
    finishSelection(1);
    releaseResources();
    return 1;
}

int runArcadeMenu(ArcadeControl *control) {
    return control->run();
}

int ArcadeControl::runPreview() {
    loadResources();
    prepareMenu();
    previewOnly = 1;
    mode = 0;
    selectionMode = 0;
    SmartIndexT<int> *selection = reinterpret_cast<SmartIndexT<int> *>(&firstClass);
    selection->setRange(8, 9);
    selection->setValue(8);
    int result = selectCar(0);
    finishSelection(result);
    releaseResources();
    return result;
}

} // namespace gt2k_menu

#if GT3_DUAL_MPEG_RPC
void setArcadeSelectStateB3a30(unsigned int control, unsigned int level) {
    reinterpret_cast<gt2k_menu::IpicControl *>(control)->setLevel(
        static_cast<gt2k_menu::ArcadeLevel>(level));
}

unsigned long getArcadeSelectStateB3a30(unsigned int control) {
    return static_cast<int>(reinterpret_cast<const gt2k_menu::IpicControl *>(control)->level());
}

unsigned long getArcadeSelectStateB3a2c(unsigned int control) {
    return static_cast<int>(reinterpret_cast<const gt2k_menu::IpicControl *>(control)->mode());
}

void setArcadeSelectStateB3ac4(unsigned int control, unsigned int movie) {
    reinterpret_cast<gt2k_menu::IpicControl *>(control)->setClassMovie(
        reinterpret_cast<gt2k_menu::Item *>(movie));
}
#else
void setArcadeSelectField3a10Jp(unsigned int control, unsigned int level) {
    reinterpret_cast<gt2k_menu::IpicControl *>(control)->setLevel(
        static_cast<gt2k_menu::ArcadeLevel>(level));
}

unsigned long arcadeSelectField3a10Jp(unsigned int control) {
    return static_cast<int>(reinterpret_cast<const gt2k_menu::IpicControl *>(control)->level());
}

unsigned long arcadeSelectField3a0cJp(unsigned int control) {
    return static_cast<int>(reinterpret_cast<const gt2k_menu::IpicControl *>(control)->mode());
}
#endif

void setArcadeSelectFlag3aa4(unsigned int control, unsigned int movie) {
#if GT3_DUAL_MPEG_RPC
    reinterpret_cast<gt2k_menu::IpicControl *>(control)->setCourseMovie(
        reinterpret_cast<gt2k_menu::Item *>(movie));
#else
    reinterpret_cast<gt2k_menu::IpicControl *>(control)->setClassMovie(
        reinterpret_cast<gt2k_menu::Item *>(movie));
#endif
}

#if !GT3_DUAL_MPEG_RPC
void setArcadeSelectFlag3a84Jp(unsigned int control, unsigned int movie) {
    reinterpret_cast<gt2k_menu::IpicControl *>(control)->setCourseMovie(
        reinterpret_cast<gt2k_menu::Item *>(movie));
}
#endif

namespace gt2k_menu {

unsigned int ArcadeControl::activeSlotValue() const {
    return slotValues[activeSlot];
}

} // namespace gt2k_menu

__asm__(".comm __tiQ29gt2k_menu13ArcadeControl,12,8");

extern "C" {
extern int rtti_ti_ArcadeControl[3] __asm__("__tiQ29gt2k_menu13ArcadeControl");
void *rtti_tf_ArcadeControl() __asm__("__tfQ29gt2k_menu13ArcadeControl");
void slot___tfQ29gt2k_menu13ArcadeControl() __asm__("__tfQ29gt2k_menu13ArcadeControl");
void slot__$_Q29gt2k_menu11IpicControl() __asm__("_$_Q29gt2k_menu11IpicControl");
void slot_updatePage__Q29gt2k_menu12ArcadeUpdate() __asm__("updatePage__Q29gt2k_menu12ArcadeUpdate");
void slot___tfQ29gt2k_menut11SmartIndexT1Zi() __asm__("__tfQ29gt2k_menut11SmartIndexT1Zi");
void slot_getValue__CQ29gt2k_menut11SmartIndexT1Zi() __asm__("getValue__CQ29gt2k_menut11SmartIndexT1Zi");
void slot_getRange__CQ29gt2k_menut11SmartIndexT1Zi() __asm__("getRange__CQ29gt2k_menut11SmartIndexT1Zi");
void slot_isValid__CQ29gt2k_menut11SmartIndexT1Zii() __asm__("isValid__CQ29gt2k_menut11SmartIndexT1Zii");
void slot_move__Q29gt2k_menut11SmartIndexT1Zii() __asm__("move__Q29gt2k_menut11SmartIndexT1Zii");
}

extern const VirtualSlot ipicControlVtable[3] __asm__("_vt$Q29gt2k_menu11IpicControl");
const VirtualSlot ipicControlVtable[3] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu13ArcadeControl),
    VIRTUAL_SLOT(_$_Q29gt2k_menu11IpicControl),
    VIRTUAL_SLOT(updatePage__Q29gt2k_menu12ArcadeUpdate),
};

extern const VirtualSlot smartIndexIntVtable[5] __asm__("_vt$Q29gt2k_menut11SmartIndexT1Zi");
const VirtualSlot smartIndexIntVtable[5] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menut11SmartIndexT1Zi),
    VIRTUAL_SLOT(getValue__CQ29gt2k_menut11SmartIndexT1Zi),
    VIRTUAL_SLOT(getRange__CQ29gt2k_menut11SmartIndexT1Zi),
    VIRTUAL_SLOT(isValid__CQ29gt2k_menut11SmartIndexT1Zii),
    VIRTUAL_SLOT(move__Q29gt2k_menut11SmartIndexT1Zii),
};

extern "C" {
void *rtti_tf_ArcadeControl() {
    if (!rtti_ti_ArcadeControl[0]) {
        rtti_tf_ControlBase();
        __rtti_si(rtti_ti_ArcadeControl, "Q29gt2k_menu13ArcadeControl", rtti_ti_ControlBase);
    }
    return rtti_ti_ArcadeControl;
}

void *arcadeIndexType() {
    if (!smartIndexIntType[0])
        __rtti_user(smartIndexIntType, "Q29gt2k_menut11SmartIndexT1Zi");
    return smartIndexIntType;
}
}
