#ifdef __GNUG__
#pragma implementation "logger_render_deferred.h"
#pragma implementation "logger_input_deferred.h"
#endif
#include <new>
#include "core/menu/operator_base.h"
#include "core/system/unit_arena_64.h"
#include "core/garage/garage_car_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_display_types.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/garage/race_category.h"
#include "core/graphics/float_limits.h"
#include "core/menu/control_base.h"
#include "core/menu/control_init_dispatch.h"
#define GT3_LOGGER_RENDER_DEFERRED
#include "core/menu/logger_control.h"
#include "core/menu/logger_session.h"
#include "core/menu/menu_entry.h"
#include "core/menu/music_logger_widgets.h"
#include "core/menu/object.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_resources.h"
#include "core/menu/raw_factory.h"
#include "core/menu/records_navigation.h"
#include "core/menu/render_base.h"
#include "core/race/dated_entry.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/map_car.h"
#include "core/race/race_mode_registry.h"
#include "core/system/database_io.h"
#include "core/system/pdistd_heap.h"
#include "core/system/video_mode.h"
#include "ee_hw.h"
#include "game/RaceReplayInformation.h"
#include "game/RaceSolitaire.h"
#include "gt3/compiler.h"
#include "gt3/edition.h"

namespace gt2k_menu {

struct LoggerControlFields {
    unsigned char controlPrefix[0x2e4];
    int replayView;
    unsigned char pageStorage[0xb5c];
    int pageIndex;

    void setField2E4(int value);
    int getFieldE44() const;
    void setFieldE44(int value);
};

} // namespace gt2k_menu

#include "logger_input_deferred.h"
#include "logger_input.h"
#include <string.h>

enum LoggerResult { LoggerClosed, LoggerLoadReplay, LoggerLoadComparison };

struct TextureResource;
struct LoggedOrganization;

struct LoggerWorker {
    int threadId;
    int completionSema;
};

extern "C" {
int disableInterrupts();
int startWorkerThread(void *threadOut, void (*entry)(void *), void *arg, int prio, void *stack, int stackSize);
void joinWorkerThread(void *thread);
void exitWorkerThread(LoggerWorker *worker);
void registerControllers__Q29gt2k_menu11ControlBase(void *control);
void unregisterControllers__Q29gt2k_menu11ControlBase(void *page);
void updateControl(void *ptr);
void setRacePageValue(LoggedOrganization *organization, int value);
void resetReplayOwner(void *navigation, int flag);
}

extern const char *regulationCategoryName(unsigned long key);
extern void relocateTextureResource(TextureResource *resource);
int takeRaceRestartSignal(void *object);
void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();
void allocateRaceSubsystems(void *ghostArg, int ghostMode);
const char *regulationRaceName(unsigned long key);
void setEntryComment(DatedEntry *entry, const char *comment) __asm__("setRaceEntryComment__FUiUl");
void updateSolitaireReplayState(void *race, int arg);
void updateRaceCameras(void *cameras, RaceOrganization *organization, void *dynamics);
void setGhostLock(GhostEntry *entry, int locked);

namespace gameAudio {
void stopPlayback();
} // namespace gameAudio

extern float loggerPlaybackSpeeds[4];
extern const char *loggerPageNames[4];

typedef gt2k_menu::LoggerTop *(*CreateLoggerTop)(int, int, int, int, int, int, int, int);
typedef gt2k_menu::LoggerReplay *(*CreateLoggerReplay)(int, int, int, int, int, int, int, int);

namespace gt2k_menu {

extern MenuEntry_24 g_loggerInitRecord[2];
extern int g_loggerInitCount;

extern __attribute__((aligned(8))) const char g_loggerPageTable[] = "menu/logger.mbl";

} // namespace gt2k_menu

int g_loggerCallback = LoggerClosed;
int g_loggerSavedMode = 0;
void *g_loggerData = 0;
void *g_loggerTarget = 0;
void *g_loggerWorkerStack = 0;
int g_loggerWorkerStackSize = 0;
int g_loggerWorkerRefCount = 0;
volatile int g_loggerWorkerStop = 0;
volatile int g_loggerWorkerDone = 0;
float g_loggerScale = 0.0f;
int g_loggerRequestedFrame = -1;
int g_loggerPendingId = -1;
int g_loggerFrame = 0;
extern unsigned int g_loggerRangeBase;
extern unsigned int g_loggerDirty;
extern unsigned int g_loggerRangeStart;
extern unsigned int g_loggerState58c;
extern unsigned int g_loggerPlaybackSpeedIndex;

__attribute__((section(".sbss"))) LoggedOrganization *g_loggerActive = 0;
__attribute__((section(".sbss"))) void *g_loggerRaceMemory = 0;
__attribute__((section(".sbss"))) void *loggerSampleBuffer = 0;
__attribute__((section(".sbss"))) int loggerSampleBufferSize = 0;
__attribute__((section(".sbss"))) LoggerWorker g_loggerWorkerThread = { 0, 0 };
__attribute__((section(".sbss"))) void *g_loggerModePtr = 0;

using gt2k_menu::LoggerSample;

struct RecordedEntry {
    unsigned char links[24];
    CarPhysics *car;
};

struct RecordedEntryList {
    int count, capacity;
    RecordedEntry **entries;
};

struct RecordedOrganization {
    int header[6];
    RecordedEntryList *entries;
    unsigned char eventData[56 - 28];
    RaceCourse *course;
    RaceSolitaire *race;
    unsigned char state[116 - 64];
    int recording;
};

struct RecorderProgress {
    gt2k_menu::RawWindow window;
    int position, total;
};

struct LoggedEntryList {
    int count, capacity;
    DatedEntry **entries;
};

struct LoggedOrganization {
    int header[6];
    LoggedEntryList *entry;
    unsigned long regulation;
    int eventData[2];
    unsigned long course;
    int courseData;
    RaceBase *race;
    unsigned char state[120 - 64];
    int paused;
    unsigned char result[2240 - 124];
    virtual ~LoggedOrganization();
};

namespace gt2k_menu {

extern void resetLoggerRenderTarget(void *target);
extern void loadControlPage(void *page, const void *path);
extern void unloadControlPage(void *ptr);
extern int g_loggerRenderFlagA;
extern int g_loggerRenderFlagB;
void releaseRaceSubsystems();
void initLoggerRender();

void *getLoggerModePtr();
float interpLoggerSegment(float x0, float x1, float y0, float y1, float x);
float integrateLoggerSegment(float x0, float x1, float y0, float y1, float lo, float hi);
void loadLoggerCourseMap();
void startLoggerProgress();
void joinLoggerWorker();
void stopLoggerWorker();
void startLoggerWorker();
void setLoggerPendingId(int id);
int takeLoggerPendingId();
unsigned int takeLoggerDirty();
void resetLoggerRangeFlags();
int launchLogger();

struct LoggerCourseSession {
    unsigned char reserved[48];
    unsigned long categoryId;
    unsigned char reservedTail[4];
    GraphRace *control;
};

struct LoggerCourseLog {
    unsigned char reserved[44];
    TextureResource *mapTexture;
};

struct LoggerInitControl {
    unsigned char control[0x28c];
    RenderBase render;
    int frame;
    PageManager pm;
};

struct LoggerStopControl {
    unsigned char controlBase[0x28c];
    RenderBase render;
    int frame;
    unsigned char page[4];
};

LoggerInput::LoggerInput() {}

LoggerInput::~LoggerInput() {}

// A button that reads as newly pressed whatever the previous frame held.
void LoggerInput::requestCameraChange() {
    current.buttons = 0x400000;
    last.mask = ~0u;
    last.buttons = 0;
    current.mask = ~0u;
}

#define SWAP_TIMES(a, b) \
    do {                 \
        float t = a;     \
        a = b;           \
        b = t;           \
    } while (0)

float LoggerData::getSpeedAt(int channel, float time) {
    time = maximum(time, 0.0f);
    float maxTime = (float)(counts[channel] - 1) * sampleStep;
    time = minimum(time, maxTime);
    int index = (int)(time / sampleStep);
    return (float)(samples[channel][index].speedAndGear >> 3) / 40.0f;
}

float LoggerData::getSample4At(float time, int channel) {
    time = maximum(time - sampleStep, 0.0f);
    float maxTime = (float)(counts[channel] - 1) * sampleStep;
    time = minimum(time, maxTime);
    int index = (int)(time / sampleStep);
    return (float)samples[channel][index].x;
}

float LoggerData::getSample6At(float time, int channel) {
    time = maximum(time - sampleStep, 0.0f);
    float maxTime = (float)(counts[channel] - 1) * sampleStep;
    time = minimum(time, maxTime);
    int index = (int)(time / sampleStep);
    return (float)samples[channel][index].z;
}

float LoggerData::getMinSpeed(float startTime, float endTime, int channel) {
    if (endTime < startTime)
        SWAP_TIMES(startTime, endTime);
    float step = sampleStep;
    float margin = 5.0f;
    float maxTime = (float)(counts[channel] - 1) * step - margin;
    if (startTime > maxTime || endTime < 0.0f) {
        return 0.0f;
    }
    int start = (int)(maximum(startTime, margin) / step);
    maxTime = minimum(endTime, maxTime) / step;
    int end = (int)maxTime;
    const LoggerSample *trace = samples[channel];
    unsigned int best = trace[start].speedAndGear >> 3;
    for (int i = start + 1; i <= end; ++i) {
        unsigned int value = trace[i].speedAndGear >> 3;
        if (value < best) {
            best = value;
        }
    }
    return (float)best / 40.0f;
}

float LoggerData::getMaxSpeed(float startTime, float endTime, int channel) {
    if (endTime < startTime)
        SWAP_TIMES(startTime, endTime);
    float step = sampleStep;
    float margin = 5.0f;
    float maxTime = (float)(counts[channel] - 1) * step - margin;
    if (startTime > maxTime || endTime < 0.0f) {
        return 0.0f;
    }
    int start = (int)(maximum(startTime, margin) / step);
    maxTime = minimum(endTime, maxTime) / step;
    int end = (int)maxTime;
    const LoggerSample *trace = samples[channel];
    unsigned int best = trace[start].speedAndGear >> 3;
    for (int i = start + 1; i <= end; ++i) {
        unsigned int value = trace[i].speedAndGear >> 3;
        if (value > best) {
            best = value;
        }
    }
    return (float)best / 40.0f;
}

float LoggerData::getAvgSpeed(float startTime, float endTime, int channel) {
    if (endTime < startTime)
        SWAP_TIMES(startTime, endTime);
    float step = sampleStep;
    float margin = 5.0f;
    float maxTime = (float)(counts[channel] - 1) * step - margin;
    if (startTime > maxTime || endTime < 0.0f) {
        return 0.0f;
    }
    int start = (int)(maximum(startTime, margin) / step);
    maxTime = minimum(endTime, maxTime) / step;
    int end = (int)maxTime;
    const LoggerSample *trace = samples[channel];
    unsigned int sum = 0;
    for (int i = start; i <= end; ++i) {
        sum += trace[i].speedAndGear >> 3;
    }
    return (float)sum / ((float)(end - start + 1) * 40.0f);
}

float LoggerData::getAvgThrottle(float startTime, float endTime, int channel) {
    if (endTime < startTime)
        SWAP_TIMES(startTime, endTime);
    float step = sampleStep;
    float margin = 5.0f;
    float maxTime = (float)(counts[channel] - 1) * step - margin;
    if (startTime > maxTime || endTime < 0.0f) {
        return 0.0f;
    }
    int start = (int)(maximum(startTime, margin) / step);
    maxTime = minimum(endTime, maxTime) / step;
    int end = (int)maxTime;
    const LoggerSample *trace = samples[channel];
    unsigned int sum = 0;
    for (int i = start; i <= end; ++i) {
        sum += trace[i].throttle;
    }
    return minimum((float)sum / ((float)(end - start + 1) * 2.55f) + 0.0005f, 100.0f);
}

#undef SWAP_TIMES

float interpLoggerSegment(float x0, float x1, float y0, float y1, float x) {
    float invDx = 1.0f / (x1 - x0);
    return ((y1 - y0) * x + (y0 * x1 - y1 * x0)) * invDx;
}

float integrateLoggerSegment(float x0, float x1, float y0, float y1, float lo, float hi) {
    if (x1 < lo || hi < x0) {
        return 0.0f;
    }
    if (x0 < lo || hi < x1) {
        float invDx = 1.0f / (x1 - x0);
        float c = y0 * x1 - y1 * x0;
        float dy = y1 - y0;
        if (x0 < lo) {
            y0 = (dy * lo + c) * invDx;
            x0 = lo;
        }
        if (hi < x1) {
            y1 = (dy * hi + c) * invDx;
            x1 = hi;
        }
    }
    return (y0 + y1) * (x1 - x0) * 0.5f;
}

void loadLoggerCourseMap() {
    LoggerCourseSession *race = reinterpret_cast<LoggerCourseSession *>(getLoggerActive());
    LoggerCourseLog *log = static_cast<LoggerCourseLog *>(race->control->getLog());
    char path[256];
    strcpy(path, "logger/");
    strcat(path, regulationCategoryName(race->categoryId));
    relocateTextureResource(static_cast<TextureResource *>(
        readDatabaseFile(path, log->mapTexture, 0x20000, 1, &databaseIoContext)));
}

} // namespace gt2k_menu

unsigned int g_loggerRangeBase = 0;
unsigned int g_loggerDirty = 0;
unsigned int g_loggerRangeStart = 0;
unsigned int g_loggerState58c = 0;
unsigned int g_loggerPlaybackSpeedIndex = 0;

float loggerPlaybackSpeeds[4] = { 1.0f, 0.5f, 0.25f, 0.0f };
const char *loggerPageNames[4] = { "top", "replay_logger", "replay_logger", "replay_logger" };

namespace gt2k_menu {

MenuEntry_24 g_loggerInitRecord[2] = {
    MenuEntry_24("logger_top_page", (void *)(CreateLoggerTop)&gt2k_menu::LoggerTop::create),
    MenuEntry_24("replay_logger", (void *)(CreateLoggerReplay)&gt2k_menu::LoggerReplay::create),
};

int g_loggerInitCount = 2;

} // namespace gt2k_menu

// Resamples one car's drive into evenly spaced samples along the course: the
// pedals and speed as the mean over each step, the position at its end.
class LoggerRecorder {
    float lastDistance;
    float speedSum, throttleSum, brakeSum;
    float prevDistance;
    float prevSpeed, prevThrottle, prevBrake;
    float prevX, prevZ;
    LoggerSample *samples;
    int *count;
    float step, inverseStep;
    float courseLength;
    CarPhysics *car;
    bool first;

public:
    LoggerRecorder(LoggerSample *samples, int *count, float step, float courseLength, CarPhysics *car) {
        this->samples = samples;
        this->count = count;
        this->step = step;
        inverseStep = 1.0f / step;
        this->courseLength = courseLength;
        this->car = car;
        *count = 0;
        first = true;
        speedSum = 0.0f;
        throttleSum = 0.0f;
        brakeSum = 0.0f;
    }

    float distance() const { return lastDistance; }

    void record() {
        if (*count >= gt2k_menu::LoggerData::capacity)
            return;
        int lap = car->state.f_434;
        float distance = car->state.progress;
        int gear = car->state.f_436;
        float speed = car->speed;
        float throttle = car->state.f_428;
        float brake = car->state.f_42c;
        float x = reinterpret_cast<MapCar *>(car)->positionX(0.0f);
        float z = reinterpret_cast<MapCar *>(car)->positionZ(0.0f);
        distance += (float)(lap - 1) * courseLength;
        if (first) {
            if (distance > 0.0f)
                distance = 0.0f;
            lastDistance = distance;
            prevDistance = distance;
            first = false;
        } else if (distance <= lastDistance) {
            distance = lastDistance;
        } else {
            lastDistance = distance;
            float start = (float)*count * step;
            float end = start + step;
            speedSum += gt2k_menu::integrateLoggerSegment(prevDistance, distance, prevSpeed, speed, start, end);
            throttleSum += gt2k_menu::integrateLoggerSegment(prevDistance, distance, prevThrottle, throttle, start, end);
            brakeSum += gt2k_menu::integrateLoggerSegment(prevDistance, distance, prevBrake, brake, start, end);
            while (end <= distance) {
                float meanSpeed = speedSum * 40.0f * inverseStep + 0.5f;
                float meanThrottle = throttleSum * 255.0f * inverseStep + 0.5f;
                float meanBrake = brakeSum * 255.0f * inverseStep + 0.5f;
                float sampleX = gt2k_menu::interpLoggerSegment(prevDistance, distance, prevX, x, end);
                float sampleZ = gt2k_menu::interpLoggerSegment(prevDistance, distance, prevZ, z, end);
                samples[*count].motion.gear = gear;
                samples[*count].motion.speed = (unsigned int)minimum(meanSpeed, 8191.0f);
                samples[*count].throttle = (unsigned int)minimum(meanThrottle, 255.0f);
                samples[*count].brake = (unsigned int)minimum(meanBrake, 255.0f);
                samples[*count].x = (short)sampleX;
                samples[*count].z = (short)sampleZ;
                ++*count;
                if (*count >= gt2k_menu::LoggerData::capacity)
                    return;
                start += step;
                end += step;
                speedSum = gt2k_menu::integrateLoggerSegment(prevDistance, distance, prevSpeed, speed, start, end);
                throttleSum = gt2k_menu::integrateLoggerSegment(prevDistance, distance, prevThrottle, throttle, start, end);
                brakeSum = gt2k_menu::integrateLoggerSegment(prevDistance, distance, prevBrake, brake, start, end);
            }
        }
        prevDistance = distance;
        prevSpeed = speed;
        prevThrottle = throttle;
        prevBrake = brake;
        prevX = x;
        prevZ = z;
    }

    // Weighs every sample 1:2:1 with its unsmoothed neighbours.
    void smooth() {
        unsigned int lastSpeed = samples[0].motion.speed;
        unsigned int lastThrottle = samples[0].throttle;
        unsigned int lastBrake = samples[0].brake;
        for (int i = 1; i < *count - 1; ++i) {
            unsigned int speed = samples[i].motion.speed;
            unsigned int throttle = samples[i].throttle;
            unsigned int brake = samples[i].brake;
            unsigned int nextSpeed = samples[i + 1].motion.speed;
            unsigned int nextThrottle = samples[i + 1].throttle;
            unsigned int nextBrake = samples[i + 1].brake;
            samples[i].motion.speed = (lastSpeed + speed * 2 + nextSpeed) >> 2;
            samples[i].throttle = (lastThrottle + throttle * 2 + nextThrottle) >> 2;
            samples[i].brake = (lastBrake + brake * 2 + nextBrake) >> 2;
            lastSpeed = speed;
            lastThrottle = throttle;
            lastBrake = brake;
        }
    }
};

// Replays the race without drawing it and logs the driven car and its rival.
void loggerWorkerEntry(void *) {
    RecordedOrganization *organization = reinterpret_cast<RecordedOrganization *>(gt2k_menu::getLoggerActive());
    RaceSolitaire *race = organization->race;
    RecordedEntryList *entries = organization->entries;
    organization->recording = 1;
    race->begin(1);
    race->v57();
    gt2k_menu::loadLoggerCourseMap();
    gt2k_menu::LoggerData *data = static_cast<gt2k_menu::LoggerData *>(gt2k_menu::getLoggerModePtr());
    float courseLength = static_cast<RecordedOrganization *>(race->organization)->course->length();
    float step = courseLength / 16383.0f;
    step = maximum(step, 0.5f);
    data->sampleStep = step;
    LoggerRecorder driver(data->samples[0], &data->counts[0], step, courseLength, entries->entries[0]->car);
    GhostEntry *ghost = race->getEntry(1);
    LoggerRecorder rival(data->samples[1], &data->counts[1], step, courseLength,
                         (ghost->activeFlag ? entries->entries[0] : entries->entries[1])->car);
    while (!g_loggerWorkerStop && takeRaceRestartSignal(race) != 1) {
        int enabled = disableInterrupts();
        if (g_loggerTarget) {
            GhostEntry *replay = race->getEntry(256);
            GhostBuffer &input = replay->recordData.buffer;
            static_cast<RecorderProgress *>(g_loggerTarget)->position = input.frameCount;
            static_cast<RecorderProgress *>(g_loggerTarget)->total = input.length();
        }
        if (enabled)
            ee_ei();
        race->update();
        driver.record();
        rival.record();
    }
    race->finish();
    organization->recording = 0;
    if (!g_loggerWorkerStop) {
        driver.smooth();
        rival.smooth();
        g_loggerWorkerDone = 1;
        g_loggerScale = driver.distance();
        gt2k_menu::startLoggerProgress();
    }
    exitWorkerThread(&g_loggerWorkerThread);
}

namespace gt2k_menu {

void startLoggerWorker() {
    stopLoggerWorker();
    int ref = g_loggerWorkerRefCount + 1;
    g_loggerWorkerStop = 0;
    g_loggerWorkerRefCount = ref;
    g_loggerWorkerDone = 0;
    startWorkerThread(&g_loggerWorkerThread, loggerWorkerEntry, 0, 10, g_loggerWorkerStack, g_loggerWorkerStackSize);
}

void joinLoggerWorker() {
    if (g_loggerWorkerRefCount != 0) {
        joinWorkerThread(&g_loggerWorkerThread);
        g_loggerWorkerRefCount--;
    }
}

void stopLoggerWorker() {
    g_loggerWorkerStop = 1;
    joinLoggerWorker();
}

int isLoggerWorkerDone() {
    return g_loggerWorkerDone;
}

void setLoggerData(void *data) {
    g_loggerData = data;
}

void setLoggerTarget(void *target) {
    g_loggerTarget = target;
}

void startLoggerProgress() {
    int enabled = disableInterrupts();
    if (g_loggerWorkerDone && g_loggerTarget) {
        RecorderProgress *target = static_cast<RecorderProgress *>(g_loggerTarget);
        target->position = 1;
        target->total = 1;
    }
    if (enabled)
        ee_ei();
}

void setLoggerPendingId(int id) {
    g_loggerPendingId = id;
}

int takeLoggerPendingId() {
    int enabled = disableInterrupts();
    int id = g_loggerPendingId;
    g_loggerPendingId = -1;
    if (enabled)
        ee_ei();
    return id;
}

unsigned int getLoggerModeFlag(int useAlt) {
    if (useAlt && g_loggerActive) {
        return 1;
    }
    return g_loggerSavedMode;
}

ReplaySession *getLoggerActive() {
    return reinterpret_cast<ReplaySession *>(g_loggerActive);
}

void *getLoggerData() {
    return g_loggerData;
}

float getLoggerScale() {
    return g_loggerScale;
}

void resetLoggerRangeFlags() {
    g_loggerRangeBase = 0;
    g_loggerDirty = 0;
    g_loggerState58c = 0;
    g_loggerPlaybackSpeedIndex = 0;
}

void setLoggerRangeBase(unsigned int v) {
    g_loggerRangeBase = v;
    g_loggerRangeStart = v;
}

unsigned int getLoggerRangeBase() {
    return g_loggerRangeBase;
}

void setLoggerState58c(unsigned int v) {
    g_loggerState58c = v;
}

void setLoggerState590(unsigned int v) {
    g_loggerPlaybackSpeedIndex = v;
}

void markLoggerDirty() {
    g_loggerDirty = 1;
}

unsigned int takeLoggerDirty() {
    int enabled = disableInterrupts();
    unsigned int dirty = g_loggerDirty;
    g_loggerDirty = 0;
    if (enabled)
        ee_ei();
    return dirty;
}

LoggerRender::LoggerRender() : replay(0) {}

LoggerRender::~LoggerRender() {}

void bindLoggerRender(char *render, int param) {
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
    void *target = reinterpret_cast<LoggerRender *>(render)->replay;
    if (target != 0) {
        resetLoggerRenderTarget(target);
    }
    reinterpret_cast<RenderBase *>(render)->RenderBase::draw(reinterpret_cast<RenderContext *>(param));
}

LoggerPage::LoggerPage(void *owner) : PageManager(owner) {}

LoggerPage::~LoggerPage() {}

int getLoggerZero() {
    return 0;
}

LoggerControl::LoggerControl() : page(this) {
    m_resultB = reinterpret_cast<int>(&page);
    pageIndex = 0;
}

LoggerControl::~LoggerControl() {}

void loadLoggerPage(void *control) {
    loadControlPage((char *)control + 0x2e8, g_loggerPageTable);
}

void unloadPage2e8(void *control) {
    unloadControlPage((char *)control + 0x2e8);
}

void initLoggerControl(unsigned char *control) {
    LoggerInitControl *ctrl = reinterpret_cast<LoggerInitControl *>(control);
    registerControllers__Q29gt2k_menu11ControlBase(ctrl);
    reinterpret_cast<ControlInitDispatch *>(ctrl)->initSub();
    ctrl->render.initRoot();
    ctrl->pm.reset(ctrl->render.getRoot(), 0);
    int count = g_loggerInitCount;
    PageRecord *recs = reinterpret_cast<PageRecord *>(g_loggerInitRecord);
    ctrl->pm.common.setRecords(recs, count, reinterpret_cast<int>(ctrl));
    ctrl->pm.local.setRecords(recs, count, reinterpret_cast<int>(ctrl));
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void finishLoggerControl(void *page) {
    LoggerStopControl *ctrl = static_cast<LoggerStopControl *>(page);
    updateControl(ctrl->page);
    setPageMode(2);
    ctrl->render.termRoot();
    unregisterControllers__Q29gt2k_menu11ControlBase(ctrl);
}

void LoggerControl::runPage(const char *name) {
    LoggedOrganization *organization = reinterpret_cast<LoggedOrganization *>(getLoggerActive());
    RaceSolitaire *race;
    int showsRace;
    if (organization) {
        race = static_cast<RaceSolitaire *>(organization->race);
        showsRace = 1;
    } else {
        race = 0;
        showsRace = 0;
    }
    // The top page covers the race whether or not there is one.
    showsRace = strcmp(name, "top") != 0;
    if (showsRace) {
        race->begin(1);
        setLoggerPendingId(0);
        g_loggerFrame = 0;
        g_loggerRequestedFrame = -1;
    }
    LoggerRender *view = &render;
    view->replay = 0;
    RecordsNavigation *navigation = reinterpret_cast<RecordsNavigation *>(&page);
    navigation->open(name, 0);
    navigation->enter(0);
    resetReplayOwner(navigation, 1);
    view->setFadeEnabled(0);
    while (!page.isDone()) {
        navigation->update();
        if (showsRace) {
            race->active = 0;
            int frame = takeLoggerPendingId();
            if (frame < 0 && g_loggerRangeBase) {
                frame = g_loggerRequestedFrame;
                g_loggerRequestedFrame = -1;
            }
            if (race->stopRequested)
                race->update();
            if (race->replayEnded() && frame < 0)
                frame = g_loggerFrame;
            if (frame >= 0) {
                updateSolitaireReplayState(race, frame);
                race->particles.reset();
                g_loggerFrame = frame;
                g_loggerRequestedFrame = -1;
            }
            int changesCamera = takeLoggerDirty();
            if (g_loggerRangeBase || frame >= 0 || changesCamera) {
                LoggerInput input;
                setGhostLock(reinterpret_cast<GhostEntry *>(&input), 1);
                race->cameras()->input = &input;
                if (changesCamera)
                    input.requestCameraChange();
                if (g_loggerRangeBase || frame >= 0)
                    changesCamera = 0;
                float speed = loggerPlaybackSpeeds[g_loggerPlaybackSpeedIndex];
                static_cast<MapClock *>(race->dynamics)->fraction = speed;
                race->frameSeconds = speed * (1.0f / VideoFrameRate);
                if (frame >= 0)
                    race->cameras()->seeked = 1;
                if (!changesCamera)
                    race->update();
                else
                    updateRaceCameras(race->cameras(), static_cast<RaceOrganization *>(race->organization),
                                      race->dynamics);
                race->cameras()->input = 0;
                if (organization->paused) {
                    g_loggerRequestedFrame = g_loggerFrame;
                    if (!g_loggerState58c)
                        g_loggerRangeBase = 0;
                }
            }
            race->active = 1;
        }
        onUpdate();
    }
    view->setFadeEnabled(1);
    navigation->finish();
    if (showsRace)
        race->finish();
}

void LoggerControl::runPages() {
    if (getLoggerActive())
        startLoggerWorker();
    pageIndex = 0;
    while (pageIndex != 4)
        runPage(loggerPageNames[pageIndex]);
    if (getLoggerActive())
        stopLoggerWorker();
}

void *getLoggerModePtr() {
    return g_loggerModePtr;
}

void LoggerControl::execute() {
    unsigned char stack[0x4000 + 64];
    unsigned char samples[0x32000];
    struct {
        unsigned int mode;
        unsigned char data[0x40000];
    } modeData;
    g_loggerWorkerStack = reinterpret_cast<void *>((reinterpret_cast<int>(stack) + 63) & ~63);
    g_loggerWorkerStackSize = 0x4000;
    loggerSampleBuffer = samples;
    loggerSampleBufferSize = sizeof(samples);
    g_loggerModePtr = &modeData;

    loadLoggerPage(this);
    initLoggerControl(reinterpret_cast<unsigned char *>(this));
    runPages();
    finishLoggerControl(this);
    unloadPage2e8(this);
}

struct ReplaySelection;
int runReplayDialog(int mode, unsigned long course, void *data, void *replay, void *storage, int capacity,
                    int category, int index, ReplaySelection *selection)
    __asm__("runRecordDialog__9gt2k_menuiUlUlPQ29gt2k_menu14RaceRecordCodePviiiT5");

// The record list fills this in for the replay it loaded.
struct ReplaySelection {
    int header[2];
    int time;
    int details[7];
    char comment[56];
    EntryDate date;
    int reserved[2];

    int load(unsigned long course, void *replay, int category, int index) {
        return runReplayDialog(21, course, 0, replay, 0, 0, category, index, this);
    }
};

struct ReplayBuffer {
    unsigned char data[0x41940 + 64];
    ~ReplayBuffer() {}
    void *aligned() { return reinterpret_cast<void *>((reinterpret_cast<int>(data) + 63) & ~63); }
};

int runRaceLogger(LoggedOrganization *organization, int useReplayedCar) {
    g_loggerActive = organization;
    setRacePageValue(organization, 1);
    LOGGER_RACE_BEGIN(race, organization, useReplayedCar);
    for (;;) {
        resetLoggerRangeFlags();
        initLoggerRender();
        LOGGER_RACE_RESOLVE(race, organization);
        RaceMenuMemory *memory = race->menuMemory();
        allocShortmenuHeap(memory->data, memory->size);
        {
            LoggerControl control;
            control.execute();
            setPageMode(1);
        }
        freeShortmenuHeap();
        if (g_loggerCallback != LoggerLoadComparison) break;

        ReplaySelection selection;
        ReplayBuffer buffer;
        RaceCategory category;
        int index;
        LoggedOrganization *current = static_cast<LoggedOrganization *>(race->organization);
        category = RACE_CATEGORY_NONE;
        parseRaceCode(regulationRaceName(current->regulation), &category, &index);
        void *replay = buffer.aligned();
        if (selection.load(current->course, replay, category, index)) {
            race->openReplay(1, replay);
            DatedEntry *entry = current->entry->entries[1];
            entry->time = selection.time;
            setEntryComment(entry, selection.comment);
            stampRaceEntry(entry, &selection.date);
        }
    }
    LOGGER_RACE_END(race, useReplayedCar);
    setRacePageValue(organization, 0);
    return 1;
}

int launchLogger() {
    g_loggerActive = 0;
    initLoggerRender();
    void *heap = pdistd::memalign(64, 0x20000);
    allocShortmenuHeap(heap, 0x20000);
    {
        LoggerControl control;
        control.execute();
        setPageMode(1);
    }
    freeShortmenuHeap();
    pdistd::free(heap);
    return 1;
}

void runSavedLogger() {
    int size = ((int)RaceModeRegistration::maximumSize + 63) & ~63;
    g_loggerWorkerDone = 0;
    g_loggerSavedMode = 1;
    g_loggerActive = 0;
    void *memory = __builtin_alloca(size);
    g_loggerRaceMemory = memory;
    gameAudio::stopPlayback();
    resetLoggerRangeFlags();
    allocateRaceSubsystems(reinterpret_cast<void *>(0x20000), 2);
    RaceSolitaire *race = 0;
    for (;;) {
        if (!race) launchLogger();
        else runRaceLogger(static_cast<LoggedOrganization *>(race->organization), 0);
        switch (g_loggerCallback) {
        case LoggerLoadReplay: {
            ReplayBuffer buffer;
            ReplaySelection selection;
            if (!selection.load(0, buffer.aligned(), 0, 0)) continue;
            if (race) {
                delete static_cast<LoggedOrganization *>(race->organization);
                RaceBase::destroy(race, 0);
            }
            RaceReplayInformation info(reinterpret_cast<ReplayHeader *>(buffer.aligned()));
            LoggedOrganization *organization = info.createOrganization();
            race = info.createRace(memory, size);
            organization->race = race;
            race->organization = organization;
            race->openReplay(0, buffer.aligned());
            setRacePageValue(organization, 1);
            DatedEntry *entry = organization->entry->entries[0];
            entry->time = selection.time;
            setEntryComment(entry, selection.comment);
            stampRaceEntry(entry, &selection.date);
        }
            continue;
        case LoggerLoadComparison:
            continue;
        case LoggerClosed:
        default:
            break;
        }
        break;
    }
    if (race) {
        delete static_cast<LoggedOrganization *>(race->organization);
        RaceBase::destroy(race, 0);
    }
    releaseRaceSubsystems();
    g_loggerSavedMode = 0;
}

void setLoggerCallback(void *cb) {
    g_loggerCallback = reinterpret_cast<int>(cb);
}

} // namespace gt2k_menu
