#include <new>
#include "core/race/dynamics_conductor.h"
#include "core/race/race_entry.h"
#include "core/race/race_event_queue.h"
#include "core/system/control.h"
#include "core/system/video_mode.h"
#include "core/menu/operator_base.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/pause_menu.h"
#include "core/race/result_bars.h"
#include "race_result.h"

static const float resultFrame = 1.0f / VideoFrameRate;

struct ResultRace {
    void *dispatch;
    ResultContext *context;
    DynamicsConductor *dynamics;
};

struct ArcadeResultContext : ResultContext {
    unsigned char event[60 - sizeof(ResultContext)];
    ResultRace *race;
};

struct ArcadeRankedCar : Standing {
    unsigned char reservedAfterIndex[8];
    EntryCarSpec spec;
};

struct ResultRowEntry {
    unsigned char header[16];
    ResultRowEntry *nextRank;
    int index;
    void *car;
    unsigned int reserved;
    EntryCarSpec spec;
    unsigned char pad208[528 - 32 - sizeof(EntryCarSpec)];
    RaceLapTime lapTime;
};

extern "C" {
int getLapCount(void *);
}

static inline int rowCount(const ResultContext *context) {
    return *reinterpret_cast<const int *>(context->standings);
}

static inline void postResultDone(ResultContext *context) {
    reinterpret_cast<RaceEventQueue *>(reinterpret_cast<unsigned char *>(context) + 0x84)->post(1, 0, 0);
}

void ResultArcade::initialize(ResultContext *context, int replay) {
    RaceResultBase::initialize(context, replay);
    int count = *reinterpret_cast<int *>(context->standings);
    window.open(count, 0, 5.0f);
    active = !replay;
    timed = static_cast<ArcadeResultContext *>(context)->race->dynamics->limits.minutes * 60000 != 0;
    for (int i = 0; i < count; ++i)
        rowFlags[i] = Racing;
    waiting = 0;
    remaining = 15.0f;
}

void ResultArcade::reset() {
    if (active)
        window.hide();
    window.clearRows();
}

// Gives a ResultArcade its sheet of car icons: the pointer lands on window.icons.
void setResultArcadeIcons(unsigned int result, unsigned int icons) {
    reinterpret_cast<ResultWindow *>(result + 12)->icons = reinterpret_cast<ResultIcon *>(icons);
}

void ResultArcade::update(ResultContext *context, Control *control) {
    RaceResultBase::update(context, control);
    if (active && complete) {
        fillFinishers(context);
        window.update();
        int skip;
        if (control->pressed() & 0x40) skip = 1;
        else skip = 0;
        advancePanel(context, skip);
    }
}

void ResultArcade::advancePanel(ResultContext *context, int skip) {
    if (!window.finished())
        return;
    if (waiting)
        remaining -= resultFrame;
    if (skip || remaining < 0.0f)
        postResultDone(context);
}

// Cars already listed keep their row; the rest take the running order.
void ResultArcade::fillFinishers(ResultContext *context) {
    if (waiting || !complete)
        return;
    RaceEntryBase *entries = reinterpret_cast<RaceEntryBase *>(context->standings);
    entries->sortByRank();
    int row = 0;
    for (Standing *entry = context->standings->first; entry; entry = entry->next) {
        int car = entry->carIndex;
        if (!rowFlags[car]) {
            EntryCarSpec *spec = reinterpret_cast<EntryCarSpec *>(reinterpret_cast<char *>(entry) + 32);
            const char *model = spec->modelId();
            window.setName(row, model, spec->specLabel());
            window.setIcon(row, car);
            if (entry->carIndex == carIndex)
                window.select(row);
        }
        ++row;
    }
}

void ResultArcade::draw(Surface *surface, void *) {
    if (active)
        window.draw(surface);
}

void ResultArcade::carFinished(ResultContext *context, int index) {
    if (!active || waiting)
        return;
    RaceEntryBase *entries = reinterpret_cast<RaceEntryBase *>(context->standings);
    entries->sortByRank();
    int row = 0;
    for (Standing *entry = context->standings->first; entry; entry = entry->next, ++row) {
        int car = entry->carIndex;
        if (rowFlags[car] || index != car)
            continue;
        rowFlags[car] = Finished;
        int count = rowCount(context);
        waiting = 1;
        for (int i = 0; i < count; ++i) {
            if (!rowFlags[i]) {
                waiting = 0;
                break;
            }
        }
        ResultWindow *panel = &window;
        EntryCarSpec *spec = &static_cast<ArcadeRankedCar *>(entry)->spec;
        const char *model = spec->modelId();
        panel->setName(row, model, spec->specLabel());
        panel->setIcon(row, car);
        updateRow(row, entry);
        if (index == carIndex)
            panel->select(row);
        return;
    }
}

void ResultArcade::finishResult(ResultContext *context) {
    if (active) {
        RaceResultBase::finishResult(context);
        window.show();
    }
}

void ResultArcade::updateRow(int row, Standing *entry) {
    ResultRowEntry *rowEntry = reinterpret_cast<ResultRowEntry *>(entry);
    if (!timed) {
        RaceLapTime *lap = &rowEntry->lapTime;
        int count = getLapCount(rowEntry->car);
        window.setTime(row, lap->totalTime, count);
    } else {
        int count = getLapCount(rowEntry->car);
        window.setLaps(row, count);
    }
}
