#pragma implementation "logger_scale.h"
#pragma implementation "logger_graph.h"
#define GT3_RAW_LIST_VTABLE_IMPL 1
#include <new>
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/surface.h"
#include "core/hud/hud_texture.h"
#include "core/menu/operator_base.h"
#include "core/menu/smart_index_double_range.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_display_types.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/menu/graph_options.h"
#include "core/menu/logger_control.h"
#include "core/menu/raw_factory.h"
#include "core/race/race_course.h"
#include "core/race/race_units.h"
#include "core/system/control_ports.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "game/RaceOrganization.h"
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "logger_graph_controls.h"
#include "logger_session.h"
#include "core/menu/logger_graph.h"

extern unsigned char steeringCurve[];
void playMenuSe(int);
int selectDisplayFont(FontDisplay *, const char *);
void formatResultTime(char *out, int time);
void drawLoggerLeader(float *x, float *y, float dx, float dy);
char *replayRootCourseMap(unsigned);

namespace pdistd {
float logf(float x);
}

extern "C" {
void displayFormatted(FontDisplay *, const char *, ...);
void displayTextFlags(FontDisplay *, int);
void displayColor(FontDisplay *, float, float, float, float);
void displayPoint(FontDisplay *, float, float, float);
void pglPushMatrix();
void pglPopMatrix();
void pglLoadIdentity();
void setHudDrawMode(int mode);
void pglColor3f(float red, float green, float blue);
void pglColor4fv(const float *color);
void pglDrawLine3f(float x0, float y0, float z0, float x1, float y1, float z1);
void pglDrawLineStrip2fv(const float *vertices, int count);
void *beginGraphCapture();
void endGraphCapture();
void replayGraphCapture(void *);
void setGraphOffset(float, float);
float secondaryMarkerDistance__C16RaceOrganizationi(const RaceOrganization *, int);
void initRawClassRegistry(void *, const gt2k_menu::RawClassDesc *) __asm__("__Q29gt2k_menu16RawClassRegistryPCQ29gt2k_menu12RawClassDesc");
void resetReplayOwner(void *, int);
int loggerLabel[6] __attribute__((aligned(8))) = { 1, 1, 1, 1, 1, 1 };
extern const char replayButtonName[] = "LoggerSector";

}

struct LoggerReplayWindowView {
    unsigned char base[260];
    gt2k_menu::PageManager *pages;
    unsigned char tail[372 - 264];
    gt2k_menu::LoggerControl *control;
};

#define DEFINE_REGISTRY(Cls, Key, Name) \
    const char *Cls::s_className = Name; \
    extern "C" { \
        extern const RawClassDesc desc##Key = { \
            Name, (RawWidgetCreateFn)(Cls *(*)(const RawWindowParam *))&Cls::create \
        }; \
        int reg##Key[sizeof(RawClassRegistry) / sizeof(int)] = { 0 }; \
    }

#define DEFINE_WINDOW_FACTORY(Cls) \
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
    }

#define DEFINE_WIDGET(Cls) \
    DEFINE_WINDOW_FACTORY(Cls) \
    Cls *Cls::create(const RawWindowParam *param) { \
        if (!checkParam(param)) \
            return 0; \
        return new Cls(param); \
    } \
    bool Cls::checkParam(const RawWindowParam *) { \
        return true; \
    }

namespace gt2k_menu {

extern "C" const char replayButtonName[];
extern "C" RawWindow *findFocusTarget(void *, const char *);
extern "C" RawWindow *findChild(void *, const char *);
RawWindow *loadChildWindow(RawWindow *, const char *, const RawWindowParam *, int);
RawWindow *createChildWindow(RawWindow *, const char *, const char *, const RawWindowParam *, int, int, int, int);
void rawWindowDrawThunk(Item *item);
void setLoggerPendingId(int);
void setLoggerState590(unsigned);
void setLoggerRangeBase(unsigned);
unsigned getLoggerRangeBase();
void markLoggerDirty();
float getLoggerScale();
LoggerData *getLoggerModePtr();
int replayDuration();
int replayLapCount();
int replayLapTime(int channel, int index);
void drawReplayRange(int duration, float left, float top, float width, float height, int index);
void resetLoggerMap(void *window);
void resetLoggerGraph(void *window);
void setLoggerData(void *);
RawWindow *loggerGraphPanel(void *owner);
void drawLoggerMarker(float center, float radius, float base, float tip);

// The graph window's name in the menu layout.
extern const char loggerGraphName[];

GraphColor throttleColors[2] = {
    { 0.25f, 1.0f, 0.15f, 1.0f }, { 0.25f, 1.0f, 0.15f, 1.0f }
};
GraphColor brakeColors[2] = {
    { 1.0f, 0.25f, 0.15f, 1.0f }, { 1.0f, 0.25f, 0.15f, 1.0f }
};
GraphColor channelColors[2] = {
    { 0.809f, 0.29f, 0.295f, 1.0f }, { 0.318f, 0.489f, 0.739f, 1.0f }
};

int replayWindowState = 0;

// The recorded race behind the graph.
struct LoggerRace {
    const VirtualSlot *vtable;
    ReplayLog *log() {
        const VirtualSlot &slot = vtable[5];
        return reinterpret_cast<ReplayLog *(*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct LoggerGrid {
    int count;
    int capacity;
    void **cars;
};

struct LoggerContext {
    unsigned char data[24];
    LoggerGrid *grid;
    unsigned char settings[32];
    LoggerRace *race;
};

inline LoggerContext *loggerContext() {
    return reinterpret_cast<LoggerContext *>(reinterpret_cast<unsigned int>(getLoggerActive()));
}

struct GraphLap {
    int index, time, valid;
    unsigned char data[6912 - 12];
};

struct GraphTrack {
    unsigned char header[300];
    GraphLap *laps;
    unsigned char data[16];
    int missing;
};

struct ReplayCarPhysics {
    unsigned char state[5800];
    float topSpeed;
};

struct ReplayCarEntry {
    unsigned char links[24];
    ReplayCarPhysics *car;
};

// The replay picture that the race window draws into.
struct ReplayBounds {
    float left, top, width, height, depth;
};

struct ReplayView {
    struct Slot {
        short adjust;
        void (*call)(void *, Surface *, int, float);
    } *dispatch;
    unsigned char data[0x978c - 4];
    int enabled;
    unsigned char settings[0xc6f4 - 0x9790];
    ReplayBounds bounds;
    void setBounds(int x, int y, int width, int height, float scale) {
        ReplayBounds *view = &bounds;
        view->left = x - width / 2;
        view->top = (y - height / 2) * VIDEO_VERTICAL_SCALE;
        view->width = width;
        view->height = height * VIDEO_VERTICAL_SCALE;
        view->depth = scale;
    }
    void render(Surface *target) {
        Slot &slot = dispatch[48];
        slot.call((char *)this + slot.adjust, target, 0, 1.0f);
    }
    void finish(Surface *target) {
        Slot &slot = dispatch[46];
        reinterpret_cast<void (*)(void *, Surface *)>(slot.call)((char *)this + slot.adjust, target);
    }
};

struct LoggerViewport {
    char window[488];
    ReplayView *race;
};

// Calls through a window's dispatch table.
struct LoggerAction {
    short adjustment;
    short reserved;
    void (*invoke)(void *, int);
};

struct LoggerActionHost {
    char object[28];
    LoggerAction *actions;
};

struct LoggerMapWindowView {
    unsigned char base[372];
    int channel;
};

inline void invokeMapAction(char *map, int slot, int value)
{
    LoggerAction *actions = reinterpret_cast<LoggerActionHost *>(map)->actions;
    actions[slot].invoke(map + actions[slot].adjustment, value);
}

struct PanelAction {
    short adjustment, reserved;
    void (*invoke)(char *, int);
};

struct LoggerPanel {
    char object[28];
    PanelAction *actions;
    void enable(int enabled) {
        PanelAction &action = actions[24];
        action.invoke((char *)this + action.adjustment, enabled);
    }
};

// The windows as their routines see them; their classes are in music_logger_widgets.h.
struct SectorList;
struct RaceGraph {
    RawWindow window;
    SectorList *sectors;
    GraphTrack *tracks[2];
    GraphLap *laps[40][2];
    float distances[40];
    int times[40][2];
    int valid[2];
    int count;
    float length, scale, selected, offset;
    char settings[1492 - 1324];
    int range;
    float height;
    void attach(SectorList *);
};

struct GraphOwner {
    unsigned char header[500];
    RaceOrganization *organization;
    struct Race {
        void *dispatch;
        struct Organization {
            unsigned char header[56];
            RaceCourse *course;
        } *organization;
    } *race;
    void *log;
    GraphTrack *tracks[2];
};

struct TrackReadouts {
    RawWindow *speed[2], *total[2], *sector[2], *average[2];
};

struct ReplayPanel {
    char data[484];
    SectorList *sectors;
    TrackReadouts readouts;
    RaceGraph *graph;
    void attach(SectorList *);
};

struct GraphPanel {
    char data[492];
    SectorList *sectors;
    RaceGraph *graph;
    char settings[20];
    TrackReadouts readouts;
    RawWindow *point;
    void attach(SectorList *);
};

struct SectorList {
    RawWindow base;
    char data[60];
    RawWindow *owner;
    int enabled;
    char state[20];
    int selected;
    int reserved[2];
    struct ReplayButtons *buttons;
    RaceGraph *graph;
};

struct ReplayButtons {
    char data[584];
    SectorList *sectors;
};

struct MapCourse {
    char data[484];
    SectorList *sectors;
};

struct LoggerModeState {
    char settings[3652];
    int mode;
};

struct LoggerPanels {
    RawWindow base;
    RawList *selection;
    LoggerModeState *state;
    RawWindow *graph;
    LoggerPanel *first, *second;
    void selectPanel();
    int panelState() const { return base.windowState(); }
};

struct GraphLayout {
    char data[492];
    RawWindow *panel;
};

struct GraphOperation {
    char data[572];
    int enabled, selection;
};

struct GraphSettings {
    RawWindow base;
    RawList *operation;
    RawList *controls;
    void activate();
};

struct MenuKeyEvent {
    Control control;
    int reserved[5];
    int up;
    int down;
    int left;
    int right;
};

struct GraphPoint {
    float x, y;
    void set(float px, float py) { x = px; y = py; }
};

struct GraphVertex {
    float x, y, z;
    // A fill column runs from the trace down to the axis.
    void setColumn(float px, float py, float axis) {
        x = px;
        y = py;
        z = 0.0f;
        this[1].x = px;
        this[1].y = axis;
        this[1].z = 0.0f;
    }
};

extern "C" GraphOptions *loggerDisplayOptions() {
    return reinterpret_cast<GraphOptions *>(loggerLabel);
}

void *replayChannel(int secondary) {
    return getLoggerActive()->control->channel(!secondary ? 256 : 1);
}

void *loggerCar(int index) {
    return loggerContext()->grid->cars[index];
}

ReplayLog *replayLog() {
    return loggerContext()->race->log();
}

int replayLapTime(int channel, int index) {
    if (!index) return replayLog()->lap(channel, 0)->time;
    return replayLog()->lap(channel, index)->time - replayLog()->lap(channel, index - 1)->time;
}

int replayDuration() {
    return loggerContext()->race->log()->duration;
}

int replayLapCount() {
    ReplayLog *log = replayLog();
    int limit = log->channels[1].state + 1;
#if !GT3_LOCALIZED_TEXT
    int laps = 0;
    while (laps < limit && log->channels[0].laps[laps].valid) ++laps;
    return laps;
#else
    int result = limit;
    for (int ch = 0; ch < 2; ++ch) {
        int laps = 0;
        while (laps < limit && log->lap(ch, laps)->valid) ++laps;
        if (laps && laps < result) result = laps;
    }
    return result;
#endif
}

DEFINE_REGISTRY(LoggerSector, LoggerSector, replayButtonName)
DEFINE_WIDGET(LoggerSector)

LoggerSector::LoggerSector(const RawWindowParam *param) : RawList(param) {
    m_layout[1] = 6.0f;
    m_vertical = 0;
    ReplayLog *log = static_cast<ReplayLog *>(getLoggerActive()->control->getLog());
    times[1] = 0;
    times[0] = 0;
    unsigned count = replayLapCount();
    for (unsigned i = 0; i < count; ++i) {
        char label[64];
        pdistd::sprintf(label, "icon_sector%d", i + 1);
        append(static_cast<RawListItem *>(createChildWindow(this, "RawListItem", label, param, 0, 0, 0, 0)), 1);
        for (unsigned j = 0; j < 2; ++j) {
            if (!static_cast<SampleSeries *>(replayChannel(j))->missing)
                times[j] = log->lap(j, i)->time;
        }
    }
}

LoggerSector::~LoggerSector() {}

int LoggerSector::selectItem(RawListItem *item) {
    int id = indexOf(item);
    setLoggerPendingId(id);
    graph->selectSector(id);
    return RawList::selectItem(item);
}

int LoggerSector::onKeyEvent(RawEvent *event) {
    if (graph->graphState()) return 0;
    return RawWindow::onKeyEvent(event);
}

int LoggerSector::onNotify(RawWindow *sender, int message, int arg) {
    if ((message == 1 || message == 3) && buttons->isHierarchyVisible()) {
        buttons->onRawSlot15(windowState());
        onRawSlot15(0);
        playMenuSe(3);
        return 0;
    }
    return RawList::onNotify(sender, message, arg);
}

DEFINE_REGISTRY(LoggerMapCourse, LoggerMapCourse, "LoggerMapCourse")
DEFINE_WIDGET(LoggerMapCourse)

LoggerMapCourse::LoggerMapCourse(const RawWindowParam *param) : RawWindow(param) {}

LoggerMapCourse::~LoggerMapCourse() {}

void LoggerMapCourse::onRawSlot13() {
    int duration = replayDuration();
    float left = getGlobalLeft();
    float top = getGlobalTop();
    float width = m_scaleX;
    float height = m_scaleY;
    drawReplayRange(duration, left, top, width, height, m_sectors->indexOf(0));
}

DEFINE_REGISTRY(LoggerRaceReplay, LoggerRaceReplay, "LoggerRaceReplay")
DEFINE_WIDGET(LoggerRaceReplay)

struct ReplayOwner {
    char data[740];
    LoggerRaceReplay *replay;
};

LoggerRaceReplay::LoggerRaceReplay(const RawWindowParam *param) : RawWindow(param) {
    reinterpret_cast<ReplayOwner *>(param->words[0])->replay = this;
    session = getLoggerActive();
    race = session->control;
}

LoggerRaceReplay::~LoggerRaceReplay() {}

void resetLoggerRenderTarget(RawWindow *window, Surface *target) __asm__("resetLoggerRenderTarget__9gt2k_menuPv");
void resetLoggerRenderTarget(RawWindow *window, Surface *target) {
    if (!window->isHierarchyVisible()) return;
    ReplayView *view = reinterpret_cast<LoggerViewport *>(window)->race;
    if (!view->enabled) return;
    target->bindDraw();
    pglClearColor(0);
    setHudDrawMode(1);
    Surface inset(*target);
    inset.setViewport(0, (int)(12 * VIDEO_VERTICAL_SCALE), 640, VideoHeight / 2);
    view->setBounds(320, 26, 120, 32, 1.3f);
    view->render(&inset);
    view->finish(target);
}

DEFINE_REGISTRY(LoggerReplayControl, LoggerReplayControl, "LoggerReplayControl")
DEFINE_WIDGET(LoggerReplayControl)

LoggerReplayControl::LoggerReplayControl(const RawWindowParam *param) : RawList(param) {
    m_vertical = 0;
}

LoggerReplayControl::~LoggerReplayControl() {}

int LoggerReplayControl::onNotify(RawWindow *sender, int type, int value) {
    switch (type) {
    case 1:
        playMenuSe(10);
        if (sender->suffixNamed("ReplayStart")) {
            setLoggerState590(0);
            setLoggerRangeBase(1);
            return 0;
        } else if (sender->suffixNamed("ReplaySlow")) {
            setLoggerState590(1);
            setLoggerRangeBase(1);
            return 0;
        } else if (sender->suffixNamed("ReplayStop")) {
            setLoggerRangeBase(0);
            return 0;
        } else if (sender->suffixNamed("ReplayCamera")) {
            markLoggerDirty();
            return 0;
        }
        break;
    case 2:
        setLoggerRangeBase(0);
    case 4:
        if (!getLoggerRangeBase() && m_windowState) {
            m_sectors->onRawSlot15(m_windowState);
            onRawSlot15(0);
            playMenuSe(3);
        }
        return 0;
    }
    return RawList::onNotify(sender, type, value);
}

DEFINE_REGISTRY(LoggerReplayRoot, LoggerReplayRoot, "LoggerReplayRoot")
DEFINE_WIDGET(LoggerReplayRoot)

LoggerReplayRoot::LoggerReplayRoot(const RawWindowParam *param) : RawWindow(param) {
    m_windowFlag = 0;
}

LoggerReplayRoot::~LoggerReplayRoot() {}

const char *replayReadoutNames[2] = { "ReplayTrackA", "ReplayTrackB" };

#define SETUP_READOUTS(names) \
    for (int i = 0; i < 2; ++i) { \
        RawWindow *row = findFocusTarget(this, names[i]); \
        readouts.speed[i] = findChild(row, "r_speed_info"); \
        readouts.total[i] = findChild(row, "r_total_info"); \
        readouts.sector[i] = findChild(row, "r_sector_info"); \
        readouts.average[i] = findChild(row, "r_average_info"); \
        if (i == 0) { \
            findChild(row, "r_icon")->setImage("icon_trackA", 0, 0); \
            findChild(row, "r_title")->setImage("title_trackA", 0, 0); \
        } else { \
            findChild(row, "r_icon")->setImage("icon_trackB", 0, 0); \
            findChild(row, "r_title")->setImage("title_trackB", 0, 0); \
            row->setLocalLeft(328.0f); \
        } \
    }

void ReplayPanel::attach(SectorList *list) {
    sectors = list;
    SETUP_READOUTS(replayReadoutNames)
}

} // namespace gt2k_menu

struct ReplayMapOwner {
    char header[484];
    char *map;
};

char *replayRootCourseMap(unsigned int owner) {
    return reinterpret_cast<ReplayMapOwner *>(owner)->map;
}

namespace gt2k_menu {

void resetLoggerMap(void *window)
{
    char *map = replayRootCourseMap((unsigned)window);
    LoggerAction *actions = reinterpret_cast<LoggerActionHost *>(map)->actions;
    actions[15].invoke(map + actions[15].adjustment, reinterpret_cast<LoggerMapWindowView *>(window)->channel);
    setLoggerRangeBase(0);
}

void activateLoggerMapRange(void *window)
{
    invokeMapAction(replayRootCourseMap((unsigned)window), 15, 0);
    invokeMapAction(replayRootCourseMap((unsigned)window), 21, 1);
    setLoggerRangeBase(1);
}

void activateLoggerMapOrigin(void *window)
{
    invokeMapAction(replayRootCourseMap((unsigned)window), 15, 0);
    invokeMapAction(replayRootCourseMap((unsigned)window), 21, 1);
    setLoggerRangeBase(0);
}

// Fills in each loaded car's top speed and total time, and its time and average
// speed over the selected sector.
void LoggerReplayRoot::onRawSlot10() {
    int index = m_sectors->indexOf(0);
    for (int i = 0; i < 2; ++i) {
        if (static_cast<SampleSeries *>(replayChannel(i))->missing)
            continue;
        char text[256];
        ReplayCarEntry *entry = static_cast<ReplayCarEntry *>(loggerCar(i));
        RawWindow *speedLabel = m_speed[i];
        pdistd::sprintf(text, "%3d%s", (int)raceUnits.speed(entry->car->topSpeed), raceUnits.speedLabel());
        speedLabel->setText(text);
        RawWindow *totalLabel = m_total[i];
        formatResultTime(text, m_sectors->time(i));
        totalLabel->setText(text);
        RawWindow *sectorLabel = m_sector[i];
        formatResultTime(text, replayLapTime(i, index));
        sectorLabel->setText(text);
        RawWindow *averageLabel = m_average[i];
        LoggerData *log = getLoggerModePtr();
        int averageSpeed = (int)raceUnits.speed(log->getAvgSpeed(m_graph->sectorStart(index), m_graph->sectorEnd(index), i));
        pdistd::sprintf(text, "%3d%s", averageSpeed, raceUnits.speedLabel());
        averageLabel->setText(text);
    }
}

int LoggerReplayRoot::onKeyEvent(RawEvent *event) {
    return RawWindow::onKeyEvent(event);
}

int LoggerReplayRoot::onNotify(RawWindow *sender, int message, int arg) {
    return RawWindow::onNotify(sender, message, arg);
}

DEFINE_REGISTRY(LoggerGraphMap, LoggerGraphMap, "LoggerGraphMap")
DEFINE_WIDGET(LoggerGraphMap)

LoggerGraphMap::LoggerGraphMap(const RawWindowParam *param) : RawWindow(param) {}

LoggerGraphMap::~LoggerGraphMap() {}

DEFINE_REGISTRY(LoggerRaceGraph, LoggerRaceGraph, "LoggerRaceGraph")
DEFINE_WIDGET(LoggerRaceGraph)

LoggerRaceGraph::LoggerRaceGraph(const RawWindowParam *param) : RawWindow(param) {
    m_graphState = 0;
    m_inputLocked = 0;
}

LoggerRaceGraph::~LoggerRaceGraph() {}

} // namespace gt2k_menu

#include "core/menu/logger_scale.h"

namespace gt2k_menu {

inline RawWindow *RawWindow::parentWindow() const {
    return dynamic_cast<RawWindow *>(m_parent);
}

void RaceGraph::attach(SectorList *list) {
    sectors = list;
    GraphOwner *owner = reinterpret_cast<GraphOwner *>(window.parentWindow());
    tracks[0] = owner->tracks[0];
    tracks[1] = owner->tracks[1];
    RaceOrganization *race = owner->organization;
    length = owner->race->organization->course->length();
    valid[0] = 0;
    valid[1] = 0;
    count = replayLapCount();
    float previous = -1.0f;
    float base = 0.0f;
    for (int i = 0; i < count; ++i) {
        for (int j = 0; j < 2; ++j) {
            GraphTrack *track = tracks[j];
            if (!track->missing) {
                GraphLap *lap = &track->laps[i];
                laps[i][j] = lap;
                times[i][j] = lap->time;
                valid[j] += lap->valid;
            }
        }
        float distance = i ? secondaryMarkerDistance__C16RaceOrganizationi(race, i - 1) : 0.0f;
        distance += base;
        if (distance <= previous) {
            base += length;
            distance += length;
        }
        distances[i] = distance;
        previous = distance;
    }
    length += base;
    scale = 1.0f;
    selected = 0.0f;
    offset = 0.0f;
    height = 800.0f;
    range = 800;
    reinterpret_cast<LoggerRaceGraph *>(this)->selectSector(0);
}

} // namespace gt2k_menu

float gt2k_menu::LoggerRaceGraph::sectorLength(int index) const
{
    float end;
    if (index != m_sectorCount - 1)
        end = m_sectorDistances[index + 1];
    else
        end = getLoggerScale();
    return end - m_sectorDistances[index];
}

namespace gt2k_menu {

void LoggerRaceGraph::selectSector(int index) {
    m_selectedDistance = m_sectorDistances[index];
}

float LoggerRaceGraph::throttleLevel(const LoggerSample *sample) {
    return sample->throttle / 255.0f;
}

float LoggerRaceGraph::brakeLevel(const LoggerSample *sample) {
    return sample->brake / 255.0f;
}

float LoggerRaceGraph::gearLevel(const LoggerSample *sample) {
    return (sample->speedAndGear & 7) / 7.0f;
}

float LoggerRaceGraph::speedKmh(const LoggerSample *sample) {
    return (sample->speedAndGear >> 3) / 40.0f * 3.6f;
}

// A trace never draws more than this many samples; wider views skip evenly.
static const int maxTraceSamples = 1000;

void LoggerRaceGraph::plotSpeed(int index, float top, float range, float (*level)(const LoggerSample *), GraphColor *color) {
    if (!loggerDisplayOptions()->tracks[index]) return;
    if (m_tracks[index]->missing) return;
    float start = m_viewStart;
    float end = m_viewEnd;
    LoggerData *log = getLoggerModePtr();
    float step = log->sampleStep;
    float rate = 1.0f / step;
    int count = log->counts[index];
    int first = (int)(start * rate) - 1;
    int last = (int)(end * rate) + 1;
    first = first > -1 ? first : 0;
    last = last < count ? last : count - 1;
    float position = first * step;
    float limit = last * step;
    if (end < position || limit < start) return;
    int stride = 1;
    int shown = last - first;
    int span = shown;
    while (shown > maxTraceSamples) {
        ++stride;
        step += log->sampleStep;
        shown = span / stride;
    }
    pglColor4fv(&color->red);
    const LoggerSample *samples = log->samples[index];
    GraphPoint points[64];
    int used = 0;
    for (int i = first; i <= last; i += stride, position += step) {
        float height = level(&samples[i]) * range + top;
        points[used].set(position, height);
        ++used;
        if (used == 64) {
            pglDrawLineStrip2fv(&points[0].x, 64);
            points[0].set(position, height);
            used = 1;
        }
    }
    if (used >= 2)
        pglDrawLineStrip2fv(&points[0].x, used);
}

void LoggerRaceGraph::fillPedal(int index, float (*level)(const LoggerSample *), GraphColor *color, float top, float range) {
    if (!loggerDisplayOptions()->tracks[index]) return;
    if (m_tracks[index]->missing) return;
    float start = m_viewStart;
    float end = m_viewEnd;
    LoggerData *log = getLoggerModePtr();
    float step = log->sampleStep;
    float rate = 1.0f / step;
    int count = log->counts[index];
    int first = (int)(start * rate) - 1;
    int last = (int)(end * rate) + 1;
    first = first > -1 ? first : 0;
    last = last < count ? last : count - 1;
    float position = first * step;
    float limit = last * step;
    if (end < position || limit < start) return;
    int stride = 1;
    int shown = last - first;
    int span = shown;
    while (shown > maxTraceSamples) {
        ++stride;
        step += log->sampleStep;
        shown = span / stride;
    }
    float red = color->red;
    float green = color->green;
    float blue = color->blue;
    float alpha = color->alpha;
    unsigned int base = pglPackColor(red, green, blue, alpha, 128.0f);
    GraphVertex *vertices = (GraphVertex *)allocateHudVertices(48);
    unsigned int *colors = (unsigned int *)allocateHudVertices(16);
    const LoggerSample *samples = log->samples[index];
    int used = 0;
    float x = position;
    for (int i = first; i <= last; i += stride, x += step) {
        float value = level(&samples[i]);
        float height = top + value * range;
        unsigned int tint = pglPackColor(red, green, blue, alpha, value * 127.0f + 128.0f);
        vertices[used].setColumn(x, height, top);
        colors[used] = tint;
        colors[used + 1] = base;
        used += 2;
        if (used == 64) {
            submitHudStrip(&vertices->x, 0, colors, 0, 64);
            vertices = (GraphVertex *)allocateHudVertices(48);
            colors = (unsigned int *)allocateHudVertices(16);
            vertices[0].setColumn(x, height, top);
            used = 0;
            colors[used++] = tint;
            colors[used++] = base;
        }
    }
    if (used >= 4)
        submitHudStrip(&vertices->x, 0, colors, 0, used);
}

// North America labels the graph in miles and mph, other regions in metres and km/h;
// the PAL graph is taller.
#if GT3_PAL_VIDEO
static const float graphViewHeight = 306.0f;
#else
static const float graphViewHeight = 268.0f;
#endif

#if GT3_US_CUSTOMARY_UNITS
static const float minorTick = 25.145937f;
static const float majorTick = 100.58375f;
#else
static const float minorTick = 25.0f;
static const float majorTick = 100.0f;
#endif

void LoggerRaceGraph::drawGrid(float top, float range, int maxSpeed) {
    float bottom = top + range;
    float start = m_viewStart;
    float end = m_viewEnd;
    int first = (int)(start / minorTick) - 1;
    int last = (int)(end / minorTick) + 1;
    pglColor3f(0.25f, 0.25f, 0.25f);
    for (int tick = first; tick <= last; ++tick) {
        if (tick & 3) {
            float position = tick * minorTick;
            pglDrawLine3f(position, top, 0.0f, position, bottom, 0.0f);
        }
    }
    for (int speed = 0; speed <= maxSpeed; speed += 25) {
#if GT3_US_CUSTOMARY_UNITS
        float level = top + range * speed / maxSpeed * 1.60934f;
#else
        float level = top + range * speed / maxSpeed;
#endif
        float shade;
        if (speed % 100 == 0)
            shade = speed == 0 ? 1.0f : 0.5f;
        else
            shade = 0.25f;
        pglColor3f(shade, shade, shade);
        pglDrawLine3f(start, level, 0.0f, end, level, 0.0f);
    }
}

void LoggerRaceGraph::drawDistanceScale(float top) {
    int first = (int)(m_viewStart / majorTick) - 1;
    int last = (int)(m_viewEnd / majorTick) + 1;
    selectDisplayFont(&hudFontDisplay, "sw_12*50");
    displayTextFlags(&hudFontDisplay, 0);
    for (int tick = first; tick <= last; ++tick) {
#if GT3_US_CUSTOMARY_UNITS || GT3_PAL_VIDEO
        int distance = (int)(tick * minorTick * 4.0f);
#else
        int distance = tick * 100;
#endif
        pglColor3f(0.5f, 0.5f, 0.5f);
        float position = distance;
        pglDrawLine3f(position, graphViewHeight, 0.0f, position, 0.0f, 0.0f);
#if GT3_US_CUSTOMARY_UNITS
        if (tick & 15) continue;
#endif
        pglColor3f(1.0f, 1.0f, 1.0f);
        displayPoint(&hudFontDisplay, position, top - 8.0f, 0.0f);
#if GT3_US_CUSTOMARY_UNITS
        displayFormatted(&hudFontDisplay, " %dml", distance / 1600);
#else
        displayFormatted(&hudFontDisplay, " %dm", distance);
#endif
    }
}

void LoggerRaceGraph::drawPedalScale(float top, int upper, int lower) {
    float end = m_viewEnd;
    float start = m_viewStart;
    float left = start + 16.0f / m_scale;
    pglColor3f(1.0f, 1.0f, 1.0f);
    pglDrawLine3f(start, top, 0.0f, end, top, 0.0f);
    selectDisplayFont(&hudFontDisplay, "sw_12*50");
    displayTextFlags(&hudFontDisplay, 0);
    pglColor3f(1.0f, 1.0f, 1.0f);
    float base = 0.0f;
    if (upper) {
        if (lower)
            base = top - 4.0f;
        else
            base = top + 4.0f;
    } else if (lower) {
        base = top - 8.0f;
    }
    displayPoint(&hudFontDisplay, left, base, 0.0f);
    displayFormatted(&hudFontDisplay, "%s", "0%");
    if (upper) {
        displayPoint(&hudFontDisplay, left, top + 50.0f - 8.0f, 0.0f);
        displayFormatted(&hudFontDisplay, "%s", "100%");
    }
    if (lower) {
        displayPoint(&hudFontDisplay, left, top - 50.0f + 4.0f, 0.0f);
        displayFormatted(&hudFontDisplay, "%s", "100%");
    }
}

void LoggerRaceGraph::drawSpeedScale(float top) {
    float left = m_viewStart + 16.0f / m_scale;
    pglColor3f(1.0f, 1.0f, 1.0f);
    selectDisplayFont(&hudFontDisplay, "sw_12*50");
    displayTextFlags(&hudFontDisplay, 0);
    for (int speed = 0; speed <= m_speedRange; speed += 100) {
#if GT3_US_CUSTOMARY_UNITS
        displayPoint(&hudFontDisplay, left, top + m_graphHeight * speed / m_speedRange * 1.60934f + 4.0f, 0.0f);
        displayFormatted(&hudFontDisplay, "%dmph", speed);
#else
        displayPoint(&hudFontDisplay, left, top + m_graphHeight * speed / m_speedRange + 4.0f, 0.0f);
        displayFormatted(&hudFontDisplay, "%dkm/h", speed);
#endif
    }
}

void drawLoggerMarker(float center, float radius, float base, float tip) {
    float *v = allocateHudVertices(3);
    v[0] = center + radius;
    v[1] = base;
    v[2] = 0.0f;
    v[3] = center - radius;
    v[4] = base;
    v[5] = 0.0f;
    v[6] = center;
    v[7] = tip;
    v[8] = 0.0f;
    submitHudStrip(v, 0, 0, 0, 3);
}

} // namespace gt2k_menu

void drawLoggerLeader(float *x, float *y, float dx, float dy)
{
    float elbowX = *x + dx * 15.0f;
    float elbowY = *y + dy * 30.0f;
    pglDrawLine3f(*x, *y, 0.0f, elbowX, elbowY, 0.0f);
    *x = elbowX + dx * 30.0f;
    *y = elbowY;
    pglDrawLine3f(elbowX, elbowY, 0.0f, *x, *y, 0.0f);
}

namespace gt2k_menu {

// The US cursor reads miles and mph instead of metres and km/h. Japan always
// puts the primary label on the left, even without a comparison lap.
void LoggerRaceGraph::drawCursor(float top, int primary, int secondary) {
    // The plot's vertical extent on screen. Labels stop at the upper edge, and a
    // leader that would cross it points down instead.
    float upperEdge = 0.0f;
    float lowerEdge = 268 * VideoHeight / 448;
    float distance = (m_viewStart + m_viewEnd) * 0.5f;
    float pixel = 1.0f / m_scale;
    float labelTop = top < upperEdge ? upperEdge : top;
    selectDisplayFont(&hudFontDisplay, "sw_12");
    displayTextFlags(&hudFontDisplay, 0);
    pglColor3f(0.9f, 0.5f, 0.1f);
    for (int i = 0; i < m_sectorCount; ++i) {
        float x = m_sectorDistances[i];
        pglDrawLine3f(x, lowerEdge, 0.0f, x, upperEdge, 0.0f);
        displayPoint(&hudFontDisplay, x + pixel * 2.0f, labelTop + 3.0f, 0.0f);
        displayFormatted(&hudFontDisplay, "%d", i + 1);
    }
    pglDrawLine3f(m_courseLength, lowerEdge, 0.0f, m_courseLength, upperEdge, 0.0f);
    pglEnable(9);
    pglDisable(6);
    pglAlphaFunc(68, 1.0f);
    pglColor3f(0.9f, 0.9f, 0.9f);
    displayPoint(&hudFontDisplay, distance + pixel * 10.0f, labelTop + 3.0f, 0.0f);
#if GT3_US_CUSTOMARY_UNITS
    displayFormatted(&hudFontDisplay, "%.3tml", (int)(distance * 1000.0f * 0.0006213727f));
#else
    displayFormatted(&hudFontDisplay, "%.1tm", (int)(distance * 10.0f));
#endif
    LoggerData *log = getLoggerModePtr();
    float scale = m_graphHeight / m_speedRange;
    float first = log->getSpeedAt(0, distance) * 3.6f;
    float second = log->getSpeedAt(1, distance) * 3.6f;
    float firstDy = -1.0f, secondDy = -1.0f;
    float dx = 1.0f / m_scale;
#if GT3_REVISED_HUD_EVENTS
    float firstDx = dx;
#endif
    if (primary && secondary) {
        if (first > second) firstDy = 1.0f;
        else secondDy = 1.0f;
#if GT3_REVISED_HUD_EVENTS
        firstDx = -dx;
#endif
    }
    if (primary) {
        float x = distance, y = first * scale + top;
        if (y - 30.0f < upperEdge) firstDy = 1.0f;
        pglColor4fv(&channelColors[0].red);
#if !GT3_REVISED_HUD_EVENTS
        drawLoggerLeader(&x, &y, -dx, firstDy);
        displayTextFlags(&hudFontDisplay, 2);
#else
        drawLoggerLeader(&x, &y, firstDx, firstDy);
        if (firstDx < 0.0f) displayTextFlags(&hudFontDisplay, 2);
#endif
        displayPoint(&hudFontDisplay, x, y, 0.0f);
#if GT3_US_CUSTOMARY_UNITS
        displayFormatted(&hudFontDisplay, "%.1tmph", (int)(first * 0.62137276f * 10.0f));
#else
        displayFormatted(&hudFontDisplay, "%.1tkm/h", (int)(first * 10.0f));
#endif
        displayTextFlags(&hudFontDisplay, 0);
    }
    if (secondary) {
        float x = distance, y = second * scale + top;
        if (y - 30.0f < upperEdge) secondDy = 1.0f;
        pglColor4fv(&channelColors[1].red);
        drawLoggerLeader(&x, &y, dx, secondDy);
        displayPoint(&hudFontDisplay, x, y, 0.0f);
#if GT3_US_CUSTOMARY_UNITS
        displayFormatted(&hudFontDisplay, "%.1tmph", (int)(second * 0.62137276f * 10.0f));
#else
        displayFormatted(&hudFontDisplay, "%.1tkm/h", (int)(second * 10.0f));
#endif
        displayTextFlags(&hudFontDisplay, 0);
    }
    pglColor3f(1.0f, 0.0f, 0.0f);
    float *v = allocateHudVertices(3);
    v[0] = distance - pixel;
    v[1] = lowerEdge;
    v[2] = 0.0f;
    v[3] = distance - pixel;
    v[4] = upperEdge;
    v[5] = 0.0f;
    v[6] = distance + pixel;
    v[7] = lowerEdge;
    v[8] = 0.0f;
    v[9] = distance + pixel;
    v[10] = upperEdge;
    v[11] = 0.0f;
    submitHudStrip(v, 0, 0, 0, 4);
    drawLoggerMarker(distance, pixel * 8.0f, labelTop + 11.0f, labelTop + 1.0f);
    pglDisable(9);
}

void LoggerRaceGraph::drawChannel(int index, float top) {
    float left = m_viewStart + 64.0f / m_scale;
    GraphColor *color = &channelColors[index];
    selectDisplayFont(&hudFontDisplay, "sw_20*200,150");
    displayTextFlags(&hudFontDisplay, 15);
    displayPoint(&hudFontDisplay, left, top + 25.0f, 0.0f);
    displayColor(&hudFontDisplay, color->red, color->green, color->blue, 0.4f);
    displayFormatted(&hudFontDisplay, "%c", "AB"[index]);
    displayTextFlags(&hudFontDisplay, 0);
}

void LoggerRaceGraph::drawPedals(int index, float top) {
    pglEnable(6);
    pglAlphaFunc(100, 0.5f);
    if (loggerDisplayOptions()->throttle) {
        float range = index == 0 ? 50.0f : -50.0f;
        fillPedal(index, LoggerRaceGraph::throttleLevel, &throttleColors[index], top, range);
    }
    if (loggerDisplayOptions()->brake) {
        float range = index == 0 ? 50.0f : -50.0f;
        fillPedal(index, LoggerRaceGraph::brakeLevel, &brakeColors[index], top, range);
    }
    pglDisable(6);
}

void LoggerRaceGraph::drawSpeed(int index, float top) {
    if (!loggerDisplayOptions()->speed) return;
    float range = m_graphHeight / m_speedRange;
    pglEnable(9);
    pglDisable(6);
    pglAlphaFunc(68, 1.0f);
    void *commands = beginGraphCapture();
    plotSpeed(index, top, range, LoggerRaceGraph::speedKmh, &channelColors[index]);
    endGraphCapture();
    pglDisable(9);
    replayGraphCapture(commands);
    setGraphOffset(1.0f, 1.0f);
    replayGraphCapture(commands);
    setGraphOffset(-1.0f, 1.0f);
    replayGraphCapture(commands);
    setGraphOffset(1.0f, -1.0f);
    replayGraphCapture(commands);
    setGraphOffset(-1.0f, -1.0f);
    replayGraphCapture(commands);
    setGraphOffset(0.0f, 0.0f);
}

// Scales proportionally with display height: 268 on 448-line NTSC, 306 on 512-line PAL.
static const int surfaceHeight = 268 * VideoHeight / 448;

// The graph is drawn once off screen, then laid over the page three times: solid,
// and twice more faintly a line apart to soften the interlace flicker.
void LoggerRaceGraph::onRawSlot13() {
    rawWindowDrawThunk(this);
    m_viewStart = m_selectedDistance - 320.0f / m_scale;
    m_viewEnd = m_viewStart + 640.0f / m_scale;
    for (int i = 0; i < m_sectorCount; ++i) {
        float start = m_sectorDistances[i];
        float end = i != m_sectorCount - 1 ? m_sectorDistances[i + 1] : getLoggerScale();
        if (end < m_viewStart || m_viewEnd < start)
            m_sectorVisible[i] = SectorHidden;
        else
            m_sectorVisible[i] = SectorVisible;
    }

    Surface surface;
    surface.setSize(640, surfaceHeight);
    surface.setFormat(0);
    surface.setFieldMode(0);
    surface.allocate();
    pglPushAttrib(2183);
    pglMatrixMode(1);
    pglPushMatrix();
    pglMatrixMode(0);
    pglPushMatrix();
    surface.bindDraw();
    pglClearColor(0);
    setHudDrawMode(1);
    pglDisable(5);
    pglDisable(4);
    pglDisable(9);
    pglDisable(6);
    pglDisable(3);
    pglDisable(15);
    pglMatrixMode(1);
    pglLoadIdentity();
    pglOrtho(m_viewStart, m_viewEnd, 0.0f, surfaceHeight, -100.0f, 100.0f);
    pglMatrixMode(0);
    pglLoadIdentity();

    int primary = !m_tracks[0]->missing && loggerDisplayOptions()->tracks[0];
    int secondary = !m_tracks[1]->missing && loggerDisplayOptions()->tracks[1];
    int rows = primary + secondary;
    int throttle = loggerDisplayOptions()->throttle;
    int brake = loggerDisplayOptions()->brake;
    int pedals = rows && (throttle || brake);
    float top = -m_scrollOffset;
    float pedalTop = 0.0f;
    if (pedals) {
        top += 4.0f;
        if (secondary) {
            drawChannel(1, top);
            drawGrid(top, 50.0f, 100);
            top += 50.0f;
        }
        pedalTop = top;
        if (primary) {
            drawChannel(0, top);
            drawGrid(top, 50.0f, 100);
            top += 50.0f;
        }
    }
    float graphTop = top + 10.0f;
    drawGrid(graphTop, m_graphHeight + 25.0f, m_speedRange + 25);
    drawDistanceScale(graphTop);
    if (pedals) {
        drawPedalScale(pedalTop, primary, secondary);
        if (primary) drawPedals(0, pedalTop);
        if (secondary) drawPedals(1, pedalTop);
    }
    drawSpeedScale(graphTop);
    if (secondary) drawSpeed(1, graphTop);
    if (primary) drawSpeed(0, graphTop);
    drawCursor(graphTop, primary, secondary);
    pglMatrixMode(1);
    pglPopMatrix();
    pglMatrixMode(0);
    pglPopMatrix();
    pglPopAttrib();

    surface.bindTexture();
    pglTexParameter(3, 0);
    pglTexParameter(2, 0);
    pglColor3f(1.0f, 1.0f, 1.0f);
    pglTexRect(0.0f, 0.0f, 640.0f, surfaceHeight, 0.0f, 0.0f, surface.width, surface.height);
    pglEnable(6);
    pglAlphaFunc(100, 1.0f / 3.0f);
    pglTexRect(0.0f, 0.0f, 640.0f, surfaceHeight - 1.0f, 0.0f, 1.0f, surface.width, surface.height);
    pglAlphaFunc(100, 0.25f);
    pglTexRect(0.0f, 1.0f, 640.0f, surfaceHeight, 0.0f, 0.0f, surface.width, surface.height - 1.0f);
    pglDisable(6);
}

void LoggerRaceGraph::selectDistance(float distance) {
    int current = m_sectors->indexOf(0);
    int index;
    for (index = 0; index < m_sectorCount; ++index) {
        if (m_sectorDistances[index] <= distance) {
            float end = index != m_sectorCount - 1 ? m_sectorDistances[index + 1] : getLoggerScale();
            if (distance < end)
                break;
        }
    }
    if (index != m_sectorCount && index != current) {
        playMenuSe(3);
        m_sectors->scrollTo(index);
    }
    m_selectedDistance = distance;
}

float LoggerRaceGraph::graphHeight() const {
    int primary = !m_tracks[0]->missing && loggerDisplayOptions()->tracks[0];
    int secondary = !m_tracks[1]->missing && loggerDisplayOptions()->tracks[1];
    int rows = primary + secondary;
    int throttle = loggerDisplayOptions()->throttle;
    int brake = loggerDisplayOptions()->brake;
    int pedals = rows && (throttle || brake);
    float extra = 0.0f;
    if (pedals)
        extra = rows * 50.0f + 4.0f;
    extra += 10.0f;
    extra += m_graphHeight;
    return extra;
}

DEFINE_REGISTRY(LoggerGraphRoot, LoggerGraphRoot, "LoggerGraphRoot")
DEFINE_WIDGET(LoggerGraphRoot)

LoggerGraphRoot::LoggerGraphRoot(const RawWindowParam *param) : RawWindow(param) {
    session = getLoggerActive();
    race = session->control;
    log = race->getLog();
    channels[0] = race->channel(256);
    channels[1] = race->channel(1);
    operation = loadChildWindow(this, "LoggerGraphOperation", param, 0);
    controls = reinterpret_cast<GraphOperation *>(findFocusTarget(operation, "GraphOperation"));
    controls->enabled = 1;
    controls->selection = 0;
    m_windowFlag = 0;
    active = 0;
}

LoggerGraphRoot::~LoggerGraphRoot() {}

const char *graphReadoutNames[2] = { "GraphTrackA", "GraphTrackB" };

void GraphPanel::attach(SectorList *list) {
    sectors = list;
    SETUP_READOUTS(graphReadoutNames)
    point = findChild(this, "graph_point");
}
#undef SETUP_READOUTS

RawWindow *loggerGraphPanel(void *owner) {
    GraphLayout *layout = reinterpret_cast<GraphLayout *>(static_cast<RawWindow *>(owner)->parentWindow());
    return layout->panel;
}

const char loggerGraphName[] = "Graph";

void resetLoggerGraph(void *window) {
    LoggerPanels *panels = static_cast<LoggerPanels *>(window);
    loggerGraphPanel(window)->onRawSlot15(panels->panelState());
    findFocusTarget(window, loggerGraphName)->onRawSlot15(panels->panelState());
    reinterpret_cast<LoggerPanel *>(panels->selection)->enable(0);
    panels->selection->onRawSlot15(0);
}

void GraphSettings::activate() {
    int tracks = 0;
    loggerGraphPanel(this)->onRawSlot15(0);
    LoggerPanel *panel = reinterpret_cast<LoggerPanel *>(loggerGraphPanel(this));
    PanelAction &focus = panel->actions[21];
    focus.invoke(reinterpret_cast<char *>(panel) + focus.adjustment, 1);
    operation->setLocalLeft((640.0f - operation->m_scaleX) * 0.5f);
    operation->setVisible(1);
    operation->onRawSlot15(base.windowState());
    controls->selectAt(0);
    GraphOptions *options = loggerDisplayOptions();
    if (options->tracks[0]) ++tracks;
    if (options->tracks[1]) tracks += 2;
    RawList *throttle = reinterpret_cast<RawList *>(findFocusTarget(controls, "GraphAccell"));
    int throttleIndex = 0;
    if (!options->throttle) throttleIndex = 1;
    throttle->selectAt(throttleIndex);
    RawList *brake = reinterpret_cast<RawList *>(findFocusTarget(controls, "GraphBrake"));
    int brakeIndex = 0;
    if (!options->brake) brakeIndex = 1;
    brake->selectAt(brakeIndex);
    RawList *speed = reinterpret_cast<RawList *>(findFocusTarget(controls, "GraphVelocity"));
    int speedIndex = 0;
    if (!options->speed) speedIndex = 1;
    speed->selectAt(speedIndex);
    reinterpret_cast<RawList *>(findFocusTarget(controls, "GraphDisplay"))->selectAt(tracks - 1);
}

// The graph is drawn shorter as the view zooms out.
int graphHeights[3] = { 800, 533, 400 };

#if GT3_JAPAN_GRAPH_FORMAT
#define POINT_SPEED_FORMAT "%d%s"
#else
#define POINT_SPEED_FORMAT "%3d%s"
#endif

// Fills in each loaded car's readouts at the selected distance and moves the
// point marker to the matching place on the course map.
// Japan prints the speed at the selected distance without padding; the other
// regions pad it to three columns.
void LoggerGraphRoot::onRawSlot10() {
    char text[256];
    LoggerData *samples = getLoggerModePtr();
    LoggerRaceGraph *plot = static_cast<LoggerRaceGraph *>(findFocusTarget(this, loggerGraphName));
    plot->m_graphHeight = graphHeights[active];
    int index = m_sectors->indexOf(0);
    for (int i = 0; i < 2; ++i) {
        if (static_cast<SampleSeries *>(replayChannel(i))->missing)
            continue;
        RawWindow *speedLabel = m_speed[i];
        pdistd::sprintf(text, POINT_SPEED_FORMAT, (int)raceUnits.speed(samples->getSpeedAt(i, plot->m_selectedDistance)), raceUnits.speedLabel());
        speedLabel->setText(text);
        RawWindow *totalLabel = m_total[i];
        formatResultTime(text, m_sectors->time(i));
        totalLabel->setText(text);
        RawWindow *sectorLabel = m_sector[i];
        formatResultTime(text, replayLapTime(i, index));
        sectorLabel->setText(text);
        RawWindow *averageLabel = m_average[i];
        LoggerData *log = getLoggerModePtr();
        pdistd::sprintf(text, "%3d%s", (int)raceUnits.speed(log->getAvgSpeed(m_graph->sectorStart(index), m_graph->sectorEnd(index), i)), raceUnits.speedLabel());
        averageLabel->setText(text);
    }

    LoggerData *log = getLoggerModePtr();
    ReplayMapTransform *map = reinterpret_cast<ReplayMapTransform *>(replayDuration());
    float distance = m_graph->m_selectedDistance;
    float x = log->getSample4At(distance, 0);
    float y = log->getSample6At(distance, 0);
    projectReplayPoint(map, x, y, &x, &y);
    RawWindow *panel = m_point->parentWindow();
    x += map->width * 0.5f;
    y += map->height * 0.5f;
    float panelWidth = panel->m_scaleX;
    x *= panelWidth / map->width;
    float panelHeight = panel->m_scaleY;
    y *= panelHeight / map->height;
    x -= m_point->m_scaleX * 0.5f;
    y -= m_point->m_scaleY * 0.5f;
    m_point->setLocalLeft(x);
    m_point->setLocalTop(y);
}
#undef POINT_SPEED_FORMAT

// A stick axis after the steering response curve, from -1 to 1.
static inline float curvedAxis(Control *control, int axis) {
    return (steeringCurve[(unsigned char)control->analog(axis)] - 128) / 127.5f;
}

static inline float log10Scale(float x) {
    return pdistd::logf(x) / 2.30259f;
}

// With the settings open, copies their choices into the graph options. Otherwise the left
// stick zooms the graph and the right stick moves along the lap and up and down the graph.
int LoggerGraphRoot::onKeyEvent(RawEvent *event) {
    LoggerRaceGraph *graph = static_cast<LoggerRaceGraph *>(findFocusTarget(this, loggerGraphName));
    graph->m_inputLocked = 0;
    graph->m_graphState = 0;
    if (operation->isHierarchyVisible()) {
        GraphOptions *options = loggerDisplayOptions();
        options->throttle = static_cast<RawList *>(findFocusTarget(controls, "GraphAccell"))->indexOf(0) == 0;
        options->brake = static_cast<RawList *>(findFocusTarget(controls, "GraphBrake"))->indexOf(0) == 0;
        options->speed = static_cast<RawList *>(findFocusTarget(controls, "GraphVelocity"))->indexOf(0) == 0;
        int tracks = static_cast<RawList *>(findFocusTarget(controls, "GraphDisplay"))->indexOf(0) + 1;
        options->tracks[0] = tracks & 1;
        options->tracks[1] = (tracks >> 1) & 1;
        return 0;
    }
    if (isHierarchyVisible()) {
        Control *control = reinterpret_cast<Control *>(event);
        switch (control->mode & padKindMask) {
        case padJoystick:
        case padAnalog:
        case padPressure: {
            float zoom = curvedAxis(control, 3);
            float along = curvedAxis(control, 0);
            float down = curvedAxis(control, 1);

            float scale = graph->m_scale;
            scale += zoom * 0.1f * (log10Scale(scale) + 1.2f);
            if (scale < 0.4f)
                scale = 0.4f;
            else if (scale > 10.0f)
                scale = 10.0f;
            graph->m_scale = scale;

            float position = graph->m_selectedDistance;
            position += along / scale * 8.0f;
            if (position < 0.0f)
                position = graph->m_courseLength;
            else if (position > graph->m_courseLength)
                position = 0.0f;
            graph->selectDistance(position);

            float limit = graph->graphHeight() - graphViewHeight + 16.0f;
            if (limit < 0.0f)
                limit = 0.0f;
            position = graph->m_scrollOffset;
            position -= down * 4.0f;
            if (position < 0.0f)
                position = 0.0f;
            else if (position > limit)
                position = limit;
            graph->m_scrollOffset = position;

            if (zoom != 0.0f)
                graph->m_inputLocked = 1;
            break;
        }
        }
    }
    return RawWindow::onKeyEvent(event);
}

int LoggerGraphRoot::onNotify(RawWindow *sender, int message, int arg) {
    LoggerRaceGraph *graph = static_cast<LoggerRaceGraph *>(findFocusTarget(this, loggerGraphName));
    if (graph->inputLocked())
        return 0;
    switch (message) {
    case 1:
        return 0;
    case 2:
        if (operation->windowState()) {
            resetLoggerGraph(this);
            playMenuSe(1);
        }
        return 0;
    case 3:
        if (sender == this) {
            if (active >= 2) {
                playMenuSe(4);
            } else {
                active++;
                playMenuSe(3);
            }
            return 0;
        }
        break;
    case 4:
        if (sender == this) {
            if (active == 0) {
                playMenuSe(4);
            } else {
                active--;
                playMenuSe(3);
            }
            return 0;
        }
        break;
    }
    return RawWindow::onNotify(sender, message, arg);
}

DEFINE_REGISTRY(LoggerRoot, LoggerRoot, "LoggerRoot")
DEFINE_WIDGET(LoggerRoot)

LoggerRoot::LoggerRoot(const RawWindowParam *param) : RawWindow(param) {
    setLoggerData(this);
    owner = param->words[0];
}

LoggerRoot::~LoggerRoot() { setLoggerData(0); }

void LoggerGraphControls::initialize() {
    RawWindow *box = findFocusTarget(this, "SectorBox");
    sectors = reinterpret_cast<SectorList *>(findFocusTarget(this, "Sectors"));
    sectors->owner = box;
    sectors->enabled = 1;
    sectors->selected = 1;
    sectors->base.setLocalLeft(0.0f);
    sectors->base.setLocalTop(0.0f);
    graph = reinterpret_cast<GraphPanel *>(findFocusTarget(this, "GraphRoot"));
    graph->attach(sectors);
    reinterpret_cast<MapCourse *>(findChild(graph, "LoggerMapCourse_GraphMode"))->sectors = sectors;
    RaceGraph *plot = reinterpret_cast<RaceGraph *>(findFocusTarget(graph, loggerGraphName));
    graph->graph = plot;
    replayWindowState = reinterpret_cast<int>(plot);
    plot->attach(sectors);
    sectors->graph = plot;
    replay = reinterpret_cast<ReplayPanel *>(findFocusTarget(this, "ReplayRoot"));
    replay->graph = plot;
    replay->attach(sectors);
    ReplayButtons *buttons = reinterpret_cast<ReplayButtons *>(findFocusTarget(this, "ReplayCtrl"));
    buttons->sectors = sectors;
    sectors->buttons = buttons;
    reinterpret_cast<LoggerPanels *>(this)->selectPanel();
}

void LoggerPanels::selectPanel() {
    first->enable(0);
    second->enable(0);
    switch (state->mode) {
    case 1: first->enable(1); break;
    case 2: second->enable(1); break;
    }
}

void LoggerGraphControls::reset() {
    selection = 0;
    resetLoggerMap(replay);
    resetLoggerGraph(graph);
}

// Up and down go to the sector list. The rest are notifications the root handles itself:
// 8 opens the graph settings, 10 and 11 switch between the replay and graph pages.
int LoggerRoot::onKeyEvent(RawEvent *event) {
    if (!isHierarchyVisible())
        return 1;
    MenuKeyEvent *key = reinterpret_cast<MenuKeyEvent *>(event);
    if (reinterpret_cast<Control *>(key)->pressed() & 0x10)
        return postNotify(8, 0);
    if (key->up)
        return m_sectors->postNotify(5, 0);
    if (key->down)
        return m_sectors->postNotify(6, 0);
    if (key->left)
        return postNotify(10, 0);
    if (key->right)
        return postNotify(11, 0);
    return RawWindow::onKeyEvent(event);
}

int LoggerRoot::onNotify(RawWindow *sender, int message, int arg) {
    LoggerPanels *panels = reinterpret_cast<LoggerPanels *>(this);
    if (!selection) {
        switch (message) {
        case 8:
            playMenuSe(10);
            if (panels->state->mode == 2) reinterpret_cast<GraphSettings *>(panels->second)->activate();
            return 0;
        case 9:
            if (panels->state->mode == 1) {
                playMenuSe(10);
                activateLoggerMapRange(panels->first);
            }
            return 0;
        case 10: goto switchPanel;
        case 11:
        switchPanel:
            int changed = 1;
            switch (panels->state->mode) {
            case 1:
                panels->state->mode = 2;
                setLoggerRangeBase(0);
                panels->graph->onRawSlot15(windowState());
                findFocusTarget(panels->first, "ReplayCtrl")->onRawSlot15(0);
                break;
            case 2:
                panels->state->mode = 1;
                break;
            default:
                changed = 0;
            }
            if (changed) playMenuSe(10);
            panels->selectPanel();
            return 0;
        }
    }
    return RawWindow::onNotify(sender, message, arg);
}

DEFINE_REGISTRY(LoggerReplay, LoggerReplay, "LoggerReplay")
DEFINE_WIDGET(LoggerReplay)

LoggerReplay::LoggerReplay(const RawWindowParam *param) : RawWindow(param) {
    replayWindowState = 0;
    root = reinterpret_cast<LoggerGraphControls *>(loadChildWindow(this, "LoggerRoot", param, 0));
    root->initialize();
    RawWindow::onRawSlot15(param->words[0]);
    root->reset();
}

LoggerReplay::~LoggerReplay() {}

int LoggerReplay::onNotify(RawWindow *button, int type, int) {
    LoggerReplayWindowView *window = reinterpret_cast<LoggerReplayWindowView *>(this);
    LoggerControl *logger = window->control;
    if (type == 2 && button->isWithinClass(replayButtonName)) {
        logger->pageIndex = 0;
        playMenuSe(1);
        logger->render.replay = 0;
        PageManager *pages = window->pages;
        pages->setSuspended();
        resetReplayOwner(pages, 0);
        return 0;
    }
    return 1;
}

extern "C" void unregisterLoggerWindowClasses() {
    reinterpret_cast<RawClassRegistry *>(regLoggerReplay)->~RawClassRegistry();
    reinterpret_cast<RawClassRegistry *>(regLoggerRoot)->~RawClassRegistry();
    reinterpret_cast<RawClassRegistry *>(regLoggerGraphRoot)->~RawClassRegistry();
    reinterpret_cast<RawClassRegistry *>(regLoggerRaceGraph)->~RawClassRegistry();
    reinterpret_cast<RawClassRegistry *>(regLoggerGraphMap)->~RawClassRegistry();
    reinterpret_cast<RawClassRegistry *>(regLoggerReplayRoot)->~RawClassRegistry();
    reinterpret_cast<RawClassRegistry *>(regLoggerReplayControl)->~RawClassRegistry();
    reinterpret_cast<RawClassRegistry *>(regLoggerRaceReplay)->~RawClassRegistry();
    reinterpret_cast<RawClassRegistry *>(regLoggerMapCourse)->~RawClassRegistry();
    reinterpret_cast<RawClassRegistry *>(regLoggerSector)->~RawClassRegistry();
}

extern "C" void registerLoggerWindowClasses() {
    initRawClassRegistry(regLoggerSector, &descLoggerSector);
    initRawClassRegistry(regLoggerMapCourse, &descLoggerMapCourse);
    initRawClassRegistry(regLoggerRaceReplay, &descLoggerRaceReplay);
    initRawClassRegistry(regLoggerReplayControl, &descLoggerReplayControl);
    initRawClassRegistry(regLoggerReplayRoot, &descLoggerReplayRoot);
    initRawClassRegistry(regLoggerGraphMap, &descLoggerGraphMap);
    initRawClassRegistry(regLoggerRaceGraph, &descLoggerRaceGraph);
    initRawClassRegistry(regLoggerGraphRoot, &descLoggerGraphRoot);
    initRawClassRegistry(regLoggerRoot, &descLoggerRoot);
    initRawClassRegistry(regLoggerReplay, &descLoggerReplay);
}

#undef DEFINE_WIDGET
#undef DEFINE_WINDOW_FACTORY
#undef DEFINE_REGISTRY

} // namespace gt2k_menu
