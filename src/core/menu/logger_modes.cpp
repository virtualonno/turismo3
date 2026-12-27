#include <new>
#include "core/menu/focus_window.h"
#include "core/menu/logger_control.h"
#include "core/menu/object_layouts.h"
#include "core/menu/raw_factory.h"
#include "music_logger_widgets.h"
#include "logger_session.h"
#include "gt3/edition.h"
#include "core/race/race_entry.h"
#include "core/race/race_units.h"
#include "core/race/show_room_car.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/garage/race_category.h"
#include "core/menu/menu_vtable_slots.h"

struct RaceDatabaseView;
extern void playMenuSe(int soundId);
extern void setRawWindowShown(unsigned int param_0, unsigned int param_1);
extern void formatResultTime(char *out, int time);
extern void *regulationRaceName(unsigned long code);
extern const char *raceCategoryPrefix(int category);
extern const char *raceCategoryDescription(RaceDatabaseView *db, unsigned long key);

extern "C" {
void resetReplayOwner(void *, int);
gt2k_menu::RawWindow *findChild(gt2k_menu::RawWindow *root, const char *name);
gt2k_menu::RawWindow *findFocusTarget(void *, const char *);
char *strcpy(char *dst, const char *src);
void deleteMenuObject(void *) __asm__("__dl__Q29gt2k_menu6ObjectPv");
void destroyRawListItemFixed(void *, int) __asm__("_$_Q29gt2k_menu16RawListItemFixed");
void destroyRawWindow(void *, int) __asm__("_$_Q29gt2k_menu9RawWindow");
void setItemText(void *, const char *) __asm__("setText__Q29gt2k_menu4ItemPCc");
void setRawWindowActiveFlag(void *, int) __asm__("setActiveFlag__Q29gt2k_menu15RawWindowActivei");
void destroyRawClassRegistry(void *, int) __asm__("_$_Q29gt2k_menu16RawClassRegistry");
void initRawClassRegistry(void *, const gt2k_menu::RawClassDesc *) __asm__("__Q29gt2k_menu16RawClassRegistryPCQ29gt2k_menu12RawClassDesc");
void *rtti_base_tf_RawListItemFixed() __asm__("__tfQ29gt2k_menu16RawListItemFixed");
extern int rtti_base_ti_RawListItemFixed[3] __asm__("__tiQ29gt2k_menu16RawListItemFixed");
extern int operatorBaseType[] __asm__("__tiQ29gt2k_menu8Operator");
extern int operatorCellTypeInfo[] __asm__("__tiQ29gt2k_menut4Cell1ZQ29gt2k_menu14OperatorHolder");
void setLoggerChildText(gt2k_menu::RawWindow *windowObj, const char *name, const char *text);
void setLoggerModeActive(void *, int);

void slot___tfQ29gt2k_menu9LoggerTop() __asm__("__tfQ29gt2k_menu9LoggerTop");
void slot_destroyLoggerTop() __asm__("destroyLoggerTop");
void slot_getClassName__CQ29gt2k_menu9LoggerTop() __asm__("getClassName__CQ29gt2k_menu9LoggerTop");
void slot_updateModeColors__Q29gt2k_menu9LoggerTop() __asm__("updateModeColors__Q29gt2k_menu9LoggerTop");
void slot_setLoggerModeActive() __asm__("setLoggerModeActive");
void slot_onNotify__Q29gt2k_menu9LoggerTopPQ29gt2k_menu9RawWindowii() __asm__("onNotify__Q29gt2k_menu9LoggerTopPQ29gt2k_menu9RawWindowii");
void slot_forwardLoggerNotification__9gt2k_menuPQ29gt2k_menu9RawWindowT1ii() __asm__("forwardLoggerNotification__9gt2k_menuPQ29gt2k_menu9RawWindowT1ii");
void slot___tfQ29gt2k_menu15LoggerTrackInfo() __asm__("__tfQ29gt2k_menu15LoggerTrackInfo");
void slot_destroyLoggerTrackInfo() __asm__("destroyLoggerTrackInfo");
void slot_getClassName__CQ29gt2k_menu15LoggerTrackInfo() __asm__("getClassName__CQ29gt2k_menu15LoggerTrackInfo");
void slot___tfQ29gt2k_menu17LoggerProgressBar() __asm__("__tfQ29gt2k_menu17LoggerProgressBar");
void slot_destroyLoggerProgressBar() __asm__("destroyLoggerProgressBar");
void slot_getClassName__CQ29gt2k_menu17LoggerProgressBar() __asm__("getClassName__CQ29gt2k_menu17LoggerProgressBar");
void slot_onProgressUpdate__Q29gt2k_menu17LoggerProgressBar() __asm__("onProgressUpdate__Q29gt2k_menu17LoggerProgressBar");
}

struct LoggerProgressBarTable {
    VirtualSlot slots[25];
    char loggerTopName[24];
    char loggerTrackInfoName[32];
    char loggerProgressBarName[32];
    char operatorListName[32];
    char operatorHolderListName[56];
    char operatorHolderName[32];
    const void *operatorBase;
    unsigned int operatorBaseOffset;
    const void *operatorCellBase;
    unsigned int operatorCellOffset;
    char operatorHolderCellName[56];
    char raceCameraBaseName[24];
    char unitArenaName[24];
    char smartIndexName[32];
    char regurationResultName[24];
    char operatorName[24];
};

extern const VirtualSlot LoggerTopDispatch[] __asm__("_vt$Q29gt2k_menu9LoggerTop");
extern const VirtualSlot LoggerTrackInfoDispatch[] __asm__("_vt$Q29gt2k_menu15LoggerTrackInfo");
extern const LoggerProgressBarTable LoggerProgressBarDispatch __asm__("_vt$Q29gt2k_menu17LoggerProgressBar");

#define DEFINE_REGISTRY(Cls, Key, Name) \
    const char *Cls::s_className = Name; \
    extern "C" { \
        extern const RawClassDesc desc##Key = { \
            Name, (RawWidgetCreateFn)(Cls *(*)(const RawWindowParam *))&Cls::create \
        }; \
        int reg##Key[sizeof(RawClassRegistry) / sizeof(int)] = { 0 }; \
    }

#define DEFINE_WIDGET(Cls) \
    const char *Cls::getClassName() const { \
        return s_className; \
    } \
    Cls *Cls::create(int word0, int word1, int word2, int word3, int word4, int word5, int word6, int word7) { \
        RawWindowParam param; \
        param.words[0] = word0; \
        param.words[1] = word1; \
        param.words[2] = word2; \
        param.words[3] = word3; \
        param.words[4] = word4; \
        param.words[5] = word5; \
        param.words[6] = word6; \
        param.words[7] = word7; \
        return create(&param); \
    } \
    Cls *Cls::create(const RawWindowParam *param) { \
        if (!checkParam(param)) \
            return 0; \
        return new Cls(param); \
    } \
    bool Cls::checkParam(const RawWindowParam *) { \
        return true; \
    }

namespace gt2k_menu {

extern void setLoggerTarget(void *);
extern void startLoggerProgress();
extern RawWindow *loadChildWindow(RawWindow *, const char *, const RawWindowParam *, int);
struct RawItemView;
extern void setRawWindowChild(RawItemView *item, const char *name);
unsigned int getLoggerModeFlag(int);
int isLoggerWorkerDone();
void setLoggerCallback(void *);

static inline void scaleWindowColors(RawWindow *window, float brightness) {
    reinterpret_cast<FocusWindow *>(window)->tint(brightness);
}

static const int kProgressCycleFrames = VideoFrameRate / 2;
static const int kProgressBlinkOnFrames = kProgressCycleFrames * 7 / 10;

struct ProgressSessionState {
    unsigned char pad00[0x74];
    int active;
};

struct ReplayTrackDate {
    unsigned int reserved;
    unsigned char first;
    unsigned char second;
    unsigned short year;
};

struct ReplayTrackEntry {
    unsigned char pad00[0x20];
    EntryCarSpec spec;
    unsigned char pad208[0x11f4 - 0x208];
    int time;
    unsigned char pad11f8[0x2124 - 0x11f8];
    char comment[0x14];
    ReplayTrackDate date;
};

struct ReplayTrackList {
    unsigned int reserved[2];
    ReplayTrackEntry **entries;
};

struct ReplaySessionInfo {
    unsigned char pad00[0x18];
    ReplayTrackList *tracks;
    unsigned char pad1c[4];
    unsigned long regulation;
    RaceDatabaseView *database;
    unsigned char pad2c[4];
    unsigned long course;
    unsigned char pad38[4];
    GraphRace *control;
};

struct LoggerPageOwner {
    unsigned char data[2892];
    int pending;
};

struct LoggerModeList {
    unsigned char base[sizeof(RawListItem)];
    int listState;
    RawListItem *first;
    RawListItem *last;
    RawListItem *selected;
    RawWindow *selection() const { return selected; }
};

DEFINE_REGISTRY(LoggerProgressBar, ProgressBar, "LoggerProgressBar")
DEFINE_WIDGET(LoggerProgressBar)

LoggerProgressBar::LoggerProgressBar(const RawWindowParam *param) : RawWindow(param) {
    position = 0;
    total = 1;
    fullWidth = *reinterpret_cast<float *>(reinterpret_cast<char *>(this) + 56);
    progress = 0;
    setRawWindowShown(reinterpret_cast<unsigned int>(this), 0);
    setWidthKeepLeft(0.0f);
    setLoggerTarget(this);
    startLoggerProgress();
}

extern "C" void destroyLoggerProgressBar(ObjectLayout *object, int flags) {
    object->dispatch = &LoggerProgressBarDispatch;
    setLoggerTarget(0);
    destroyRawWindow(object, 0);
    if (flags & 1)
        deleteMenuObject(object);
}

void LoggerProgressBar::onProgressUpdate() {
    RawWindow *loading = findChild(this, "progress_loading");
    RawWindow *processing = findChild(this, "progress_processing");
    RawWindow *done = findChild(this, "progress_done");
    progress++;
    if (progress >= kProgressCycleFrames) {
        progress = 0;
    }
    int blinkOn = (progress < kProgressBlinkOnFrames);
    loading->setVisible(0);
    processing->setVisible(0);
    done->setVisible(0);
    if (position == 0) {
        ProgressSessionState *session = reinterpret_cast<ProgressSessionState *>(getLoggerActive());
        setWidthKeepLeft(0.0f);
        if (session != 0 && session->active != 0) {
            setVisible(1);
            if (blinkOn) {
                loading->setVisible(1);
            }
        } else {
            setVisible(0);
        }
        return;
    }
    setVisible(1);
    float width = fullWidth * static_cast<float>(position) / static_cast<float>(total);
    setWidthKeepLeft(width);
    if (position >= total) {
        done->setVisible(1);
    } else if (blinkOn) {
        processing->setVisible(1);
    }
}

DEFINE_REGISTRY(LoggerTrackInfo, TrackInfo, "LoggerTrackInfo")
DEFINE_WIDGET(LoggerTrackInfo)

LoggerTrackInfo::LoggerTrackInfo(const RawWindowParam *param) : RawListItemFixed(param) {}

extern "C" void destroyLoggerTrackInfo(ObjectLayout *object, int flags) {
    object->dispatch = LoggerTrackInfoDispatch;
    destroyRawListItemFixed(object, 0);
    if (flags & 1)
        deleteMenuObject(object);
}

static const char *trackLoadNames[2] = {
    "gadget_load_a",
    "gadget_load_b",
};

void initializeTrackInfo(RawWindow *window, ReplaySession *sessionPtr, int index) {
    ReplaySessionInfo *session = reinterpret_cast<ReplaySessionInfo *>(sessionPtr);
    setRawWindowChild(reinterpret_cast<RawItemView *>(findChild(window, "item_load")),
                      trackLoadNames[index]);
    if (!session)
        return;

    RaceDatabaseView *database = session->database;
    int mask = index == 0 ? 256 : 1;
    void *channel = session->control->channel(mask);
    if (*reinterpret_cast<int *>(reinterpret_cast<char *>(channel) + 0x140) == 0) {
        ReplayTrackEntry *entry = session->tracks->entries[index];
        EntryCarSpec *spec = &entry->spec;
        char text[256];
        pdistd::sprintf(text, "%s %s", spec->modelId(), spec->specLabel());
        setLoggerChildText(window, "list_track_car_info", text);

        ShowRoomCar showRoom;
        showRoom.setup(reinterpret_cast<CarEquipments *>(spec), 0);
        int rpm;
        pdistd::sprintf(text, "%d%s", showRoom.peakPower(&rpm, 0, 0), raceUnits.powerLabel());
        setLoggerChildText(window, "list_track_power_info", text);

        formatResultTime(text, entry->time);
        setLoggerChildText(window, "list_track_time_info", text);
        setLoggerChildText(window, "list_track_comment_info", entry->comment);

        ReplayTrackDate *date = &entry->date;
#if !GT3_LOCALIZED_TEXT
        pdistd::sprintf(text, "%04d/%02d/%02d", date->year, date->second, date->first);
#else
        pdistd::sprintf(text, "%02d/%02d/%04d", date->first, date->second, date->year);
#endif
        setLoggerChildText(window, "list_track_date_info", text);
    }

    char modeText[256];
    void *code = regulationRaceName(session->regulation);
    RaceCategory category;
    int raceNo = -1;
    parseRaceCode((const char *)code, &category, &raceNo);
    const char *prefix = raceCategoryPrefix(category);
    switch (category) {
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
        pdistd::sprintf(modeText, "%s%d", prefix, raceNo + 1);
        break;
    default:
        strcpy(modeText, prefix);
        break;
    }
    setLoggerChildText(window, "list_track_mode_info", modeText);
    setLoggerChildText(window, "list_track_course_info",
                        raceCategoryDescription(database, session->course));
}

extern "C" void setLoggerChildText(RawWindow *windowObj, const char *name, const char *text) {
    RawWindow *child = findChild(windowObj, name);
    if (child)
        child->Item::setText(text);
}

int forwardLoggerNotification(RawWindow *window, RawWindow *sender, int message, int arg) {
    if (message == 1 && sender != window) {
        window->postNotify(1, 0);
        return 0;
    }
    return 1;
}

DEFINE_REGISTRY(LoggerTop, Top, "LoggerTop")
DEFINE_WIDGET(LoggerTop)

const char *trackInfoNames[2] = { "TrackA", "TrackB" };

LoggerTop::LoggerTop(const RawWindowParam *param) : RawWindow(param) {
    pending = 0;
    m_windowFlag = 0;
    trackSelect = loadChildWindow(this, "RawWindow_TrackSelect", param, 0);
    reinterpret_cast<int *>(trackSelect)[92] = 0;
    ReplaySession *session = getLoggerActive();
    for (int i = 0; i < 2; ++i) {
        tracks[i] = findFocusTarget(this, trackInfoNames[i]);
        initializeTrackInfo(tracks[i], session, i);
    }
    setLoggerModeActive(this, param->words[0]);
    progressBar = loadChildWindow(this, "LoggerProgressBar_Creating", param, 0);
}

extern "C" void destroyLoggerTop(ObjectLayout *object, int flags) {
    object->dispatch = LoggerTopDispatch;
    destroyRawWindow(object, 0);
    if (flags & 1)
        deleteMenuObject(object);
}

extern "C" {
extern const char focusName[] = "LoggerMode";

void setLoggerModeActive(void *pagePtr, int active) {
    gt2k_menu::LoggerTop *pageObj = reinterpret_cast<gt2k_menu::LoggerTop *>(pagePtr);
    setRawWindowActiveFlag(pageObj, active);
    findFocusTarget(pageObj->trackSelectWindow(), focusName)->onRawSlot15(active);
}
}

int LoggerTop::onNotify(RawWindow *sender, int message, int arg) {
    LoggerControl *page = reinterpret_cast<LoggerControl *>(m_windowState);
    switch (message) {
    case 1:
        if (sender->suffixNamed("TrackA")) {
            if (!getLoggerModeFlag(0)) {
                playMenuSe(4);
                return 0;
            }
            page->pageIndex = 4;
            setLoggerCallback(reinterpret_cast<void *>(1));
        } else if (sender->suffixNamed("TrackB")) {
            if (!getLoggerModeFlag(1)) {
                playMenuSe(4);
                return 0;
            }
            page->pageIndex = 4;
            setLoggerCallback(reinterpret_cast<void *>(2));
        } else if (sender->suffixNamed("Exit")) {
            goto exitLogger;
        } else if (!isLoggerWorkerDone()) {
            playMenuSe(4);
            return 0;
        } else if (sender->suffixNamed("Replay")) {
            page->pageIndex = 1;
        } else if (sender->suffixNamed("Graph")) {
            page->pageIndex = 2;
        } else {
            break;
        }
        playMenuSe(7);
        goto finish;
    case 2:
    exitLogger:
        setLoggerCallback(0);
        page->pageIndex = 4;
        playMenuSe(1);
    finish:
        LoggerPageOwner *owner = reinterpret_cast<LoggerPageOwner **>(this)[65];
        owner->pending = 1;
        resetReplayOwner(owner, 0);
        return 0;
    }
    return 1;
}

void LoggerTop::updateModeColors() {
    LoggerModeList *modes = reinterpret_cast<LoggerModeList *>(findFocusTarget(this, focusName));
    int period = VideoFrameRate / 2;
    if (++pending >= period) pending = 0;
    RawWindow *current = modes->selection();
    float scale = (float)pending / (float)period + 1.0f;
    int replay = 1, graph = 1, track = 1;
    if (current->suffixNamed("Replay")) {
        if (!isLoggerWorkerDone()) scale *= 0.5f;
        replay = 0;
    }
    if (current->suffixNamed("Graph")) {
        if (!isLoggerWorkerDone()) scale *= 0.5f;
        graph = 0;
    }
    if (current->suffixNamed("TrackA")) {
        if (!getLoggerModeFlag(0)) scale *= 0.5f;
        track = 0;
    }
    scaleWindowColors(current, scale);
    if (replay) {
        RawWindow *button = findFocusTarget(modes, "Replay");
        float intensity = 1.0f;
        if (!isLoggerWorkerDone()) intensity = 0.5f;
        scaleWindowColors(button, intensity);
    }
    if (graph) {
        RawWindow *button = findFocusTarget(modes, "Graph");
        float intensity = 1.0f;
        if (!isLoggerWorkerDone()) intensity = 0.5f;
        scaleWindowColors(button, intensity);
    }
    if (track) {
        RawWindow *button = findFocusTarget(modes, "TrackA");
        if (!getLoggerModeFlag(0)) scaleWindowColors(button, 0.5f);
    }
}

extern "C" void unregisterLoggerTopClasses() {
    destroyRawClassRegistry(regTop, 2);
    destroyRawClassRegistry(regTrackInfo, 2);
    destroyRawClassRegistry(regProgressBar, 2);
}

extern "C" void registerLoggerTopClasses() {
    initRawClassRegistry(regProgressBar, &descProgressBar);
    initRawClassRegistry(regTrackInfo, &descTrackInfo);
    initRawClassRegistry(regTop, &descTop);
}

#undef DEFINE_WIDGET
#undef DEFINE_REGISTRY

} // namespace gt2k_menu

__asm__(".comm __tiQ29gt2k_menu15LoggerTrackInfo,12,8\n"
        ".comm __tiQ29gt2k_menu9LoggerTop,12,8");

extern "C" {

extern int rtti_ti_LoggerTop[3] __asm__("__tiQ29gt2k_menu9LoggerTop");
void *rtti_tf_LoggerTop() __asm__("__tfQ29gt2k_menu9LoggerTop");
void *rtti_tf_LoggerTop() {
    if (!rtti_ti_LoggerTop[0]) {
        rtti_base_tf_RawWindow();
        __rtti_si(rtti_ti_LoggerTop, LoggerProgressBarDispatch.loggerTopName, rtti_base_ti_RawWindow);
    }
    return rtti_ti_LoggerTop;
}

extern int rtti_ti_LoggerTrackInfo[3] __asm__("__tiQ29gt2k_menu15LoggerTrackInfo");
void *rtti_tf_LoggerTrackInfo() __asm__("__tfQ29gt2k_menu15LoggerTrackInfo");
void *rtti_tf_LoggerTrackInfo() {
    if (!rtti_ti_LoggerTrackInfo[0]) {
        rtti_base_tf_RawListItemFixed();
        __rtti_si(rtti_ti_LoggerTrackInfo, LoggerProgressBarDispatch.loggerTrackInfoName, rtti_base_ti_RawListItemFixed);
    }
    return rtti_ti_LoggerTrackInfo;
}

}

void loggerProgressBarSetTotal(unsigned int bar, unsigned int total) {
    reinterpret_cast<gt2k_menu::LoggerProgressBar *>(bar)->setTotal(total);
}

void loggerProgressBarSetPosition(unsigned int bar, unsigned int position) {
    reinterpret_cast<gt2k_menu::LoggerProgressBar *>(bar)->setPosition(position);
}

__asm__(".comm __tiQ29gt2k_menu17LoggerProgressBar,12,8");

extern "C" {

extern int rtti_ti_LoggerProgressBar[3] __asm__("__tiQ29gt2k_menu17LoggerProgressBar");
void *rtti_tf_LoggerProgressBar() __asm__("__tfQ29gt2k_menu17LoggerProgressBar");
void *rtti_tf_LoggerProgressBar() {
    if (!rtti_ti_LoggerProgressBar[0]) {
        rtti_base_tf_RawWindow();
        __rtti_si(rtti_ti_LoggerProgressBar, LoggerProgressBarDispatch.loggerProgressBarName, rtti_base_ti_RawWindow);
    }
    return rtti_ti_LoggerProgressBar;
}

}

extern const VirtualSlot LoggerTopDispatch[] = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu9LoggerTop),
    VIRTUAL_SLOT(destroyLoggerTop),
    VIRTUAL_SLOT(onUpdate__Q29gt2k_menu14RawWindowWave4),
    VIRTUAL_SLOT(drawClipped__Q29gt2k_menu13RawWindowClip),
    VIRTUAL_SLOT(rawWindowShown__FUi),
    VIRTUAL_SLOT(startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv),
    VIRTUAL_SLOT(onScaleHook__Q29gt2k_menu5Image),
    VIRTUAL_SLOT(onStartHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onEndHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(getClassName__CQ29gt2k_menu9LoggerTop),
    VIRTUAL_SLOT(updateModeColors__Q29gt2k_menu9LoggerTop),
    VIRTUAL_SLOT(rawWindowSlot11Noop),
    VIRTUAL_SLOT(rawWindowSlot12Noop),
    VIRTUAL_SLOT(rawWindowDrawThunk__9gt2k_menuPQ29gt2k_menu4Item),
    VIRTUAL_SLOT(drawDebugBounds__Q29gt2k_menu9RawWindow),
    VIRTUAL_SLOT(setLoggerModeActive),
    VIRTUAL_SLOT(dispatchKeyEvent__Q29gt2k_menu9RawWindow),
    VIRTUAL_SLOT(onKeyEvent__Q29gt2k_menu9RawWindowPQ29gt2k_menu8RawEvent),
    VIRTUAL_SLOT(onNotify__Q29gt2k_menu9LoggerTopPQ29gt2k_menu9RawWindowii),
    VIRTUAL_SLOT(relayNotify__Q29gt2k_menu14RawWindowWave4PQ29gt2k_menu9RawWindowT1ii),
    VIRTUAL_SLOT(dispatchNotify__Q29gt2k_menu14RawWindowWave4ii),
    VIRTUAL_SLOT(setFocusTree__Q29gt2k_menu14RawWindowWave4i),
    VIRTUAL_SLOT(setFocus__Q29gt2k_menu9RawWindowi),
    VIRTUAL_SLOT(rawWindowChildAttachedNoop),
    VIRTUAL_SLOT(setRawWindowShown__FUiUi),
};

extern const VirtualSlot LoggerTrackInfoDispatch[] = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu15LoggerTrackInfo),
    VIRTUAL_SLOT(destroyLoggerTrackInfo),
    VIRTUAL_SLOT(onUpdate__Q29gt2k_menu14RawWindowWave4),
    VIRTUAL_SLOT(drawClipped__Q29gt2k_menu13RawWindowClip),
    VIRTUAL_SLOT(rawWindowShown__FUi),
    VIRTUAL_SLOT(startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv),
    VIRTUAL_SLOT(onScaleHook__Q29gt2k_menu5Image),
    VIRTUAL_SLOT(onStartHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onEndHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(getClassName__CQ29gt2k_menu15LoggerTrackInfo),
    VIRTUAL_SLOT(rawWindowSlot10Noop),
    VIRTUAL_SLOT(rawWindowSlot11Noop),
    VIRTUAL_SLOT(rawWindowSlot12Noop),
    VIRTUAL_SLOT(rawWindowDrawThunk__9gt2k_menuPQ29gt2k_menu4Item),
    VIRTUAL_SLOT(drawDebugBounds__Q29gt2k_menu9RawWindow),
    VIRTUAL_SLOT(setActiveFlag__Q29gt2k_menu15RawWindowActivei),
    VIRTUAL_SLOT(dispatchKeyEvent__Q29gt2k_menu9RawWindow),
    VIRTUAL_SLOT(onKeyEvent__Q29gt2k_menu9RawWindowPQ29gt2k_menu8RawEvent),
    VIRTUAL_SLOT(forwardLoggerNotification__9gt2k_menuPQ29gt2k_menu9RawWindowT1ii),
    VIRTUAL_SLOT(relayNotify__Q29gt2k_menu14RawWindowWave4PQ29gt2k_menu9RawWindowT1ii),
    VIRTUAL_SLOT(dispatchNotify__Q29gt2k_menu14RawWindowWave4ii),
    VIRTUAL_SLOT(setFocusTree__Q29gt2k_menu14RawWindowWave4i),
    VIRTUAL_SLOT(setFocus__Q29gt2k_menu11RawListItemi),
    VIRTUAL_SLOT(rawWindowChildAttachedNoop),
    VIRTUAL_SLOT(setRawWindowShown__FUiUi),
};

extern const LoggerProgressBarTable LoggerProgressBarDispatch = {
    {
        VIRTUAL_SLOT(__tfQ29gt2k_menu17LoggerProgressBar),
        VIRTUAL_SLOT(destroyLoggerProgressBar),
        VIRTUAL_SLOT(onUpdate__Q29gt2k_menu14RawWindowWave4),
        VIRTUAL_SLOT(drawClipped__Q29gt2k_menu13RawWindowClip),
        VIRTUAL_SLOT(rawWindowShown__FUi),
        VIRTUAL_SLOT(startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv),
        VIRTUAL_SLOT(onScaleHook__Q29gt2k_menu5Image),
        VIRTUAL_SLOT(onStartHook__Q29gt2k_menu10Transitive),
        VIRTUAL_SLOT(onEndHook__Q29gt2k_menu10Transitive),
        VIRTUAL_SLOT(getClassName__CQ29gt2k_menu17LoggerProgressBar),
        VIRTUAL_SLOT(onProgressUpdate__Q29gt2k_menu17LoggerProgressBar),
        VIRTUAL_SLOT(rawWindowSlot11Noop),
        VIRTUAL_SLOT(rawWindowSlot12Noop),
        VIRTUAL_SLOT(rawWindowDrawThunk__9gt2k_menuPQ29gt2k_menu4Item),
        VIRTUAL_SLOT(drawDebugBounds__Q29gt2k_menu9RawWindow),
        VIRTUAL_SLOT(setActiveFlag__Q29gt2k_menu15RawWindowActivei),
        VIRTUAL_SLOT(dispatchKeyEvent__Q29gt2k_menu9RawWindow),
        VIRTUAL_SLOT(onKeyEvent__Q29gt2k_menu9RawWindowPQ29gt2k_menu8RawEvent),
        VIRTUAL_SLOT(onNotify__Q29gt2k_menu9RawWindowPQ29gt2k_menu9RawWindowii),
        VIRTUAL_SLOT(relayNotify__Q29gt2k_menu14RawWindowWave4PQ29gt2k_menu9RawWindowT1ii),
        VIRTUAL_SLOT(dispatchNotify__Q29gt2k_menu14RawWindowWave4ii),
        VIRTUAL_SLOT(setFocusTree__Q29gt2k_menu14RawWindowWave4i),
        VIRTUAL_SLOT(setFocus__Q29gt2k_menu9RawWindowi),
        VIRTUAL_SLOT(rawWindowChildAttachedNoop),
        VIRTUAL_SLOT(setRawWindowShown__FUiUi),
    },
    "Q29gt2k_menu9LoggerTop",
    "Q29gt2k_menu15LoggerTrackInfo",
    "Q29gt2k_menu17LoggerProgressBar",
    "Q29gt2k_menu12OperatorList",
    "Q29gt2k_menut4List1ZQ29gt2k_menu14OperatorHolder",
    "Q29gt2k_menu14OperatorHolder",
    operatorBaseType,
    0x40000000,
    operatorCellTypeInfo,
    0x40000028,
    "Q29gt2k_menut4Cell1ZQ29gt2k_menu14OperatorHolder",
    "14RaceCameraBase",
    "t9UnitArena1Ui64",
    "Q29gt2k_menut11SmartIndexT1Zi",
    "16RegurationResult",
    "Q29gt2k_menu8Operator",
};
