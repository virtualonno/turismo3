#include "race_modes.h"
#include "core/race/race_entry.h"
#include "core/system/control.h"
#include "core/system/video_mode.h"
#include <new>
#include "core/menu/operator_base.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_display_types.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"
#include "race_result.h"

static const float resultFrame = 1.0f / VideoFrameRate;

struct RaceDatabaseView;
extern int racePoints(const RaceDatabaseView *, int position);

extern "C" {
void post__14RaceEventQueueiii(void *, int, int, int);
void fillRaceResultEntries(void *, ResultContext *);
}

struct RankedChampionshipCar : Standing {
    unsigned char reservedAfterIndex[8];
    EntryCarSpec spec;
    unsigned char padAfterSpec[0x20fc - sizeof(Standing) - 8 - sizeof(EntryCarSpec)];
    int points;
};

struct ChampionshipResultContext : ResultContext {
    unsigned char reservedAfterStandings[12];
    RaceDatabaseView *event;
    unsigned char reservedAfterEvent[88];
    unsigned char queue[0x820];
};

struct ChampionshipEntryRow {
    unsigned char header[16];
    ChampionshipEntryRow *nextRank;
    int index;
    void *car;
    unsigned int reserved;
    EntryCarSpec spec;
};

struct ChampionshipEntryGroup {
    unsigned int count;
    unsigned int capacity;
    ChampionshipEntryRow **entries;
    ChampionshipEntryRow *first;
    ChampionshipEntryRow *last;
    ChampionshipEntryRow *leader;
};

struct ChampionshipResultRace {
    unsigned char header[24];
    ChampionshipEntryGroup *entries;
};

static inline int rowCount(const ResultContext *context) {
    return *reinterpret_cast<const int *>(context->standings);
}

void ResultChampionship::initialize(ResultContext *context, int replay) {
    ResultArcade::initialize(context, replay);
    remaining = 10.0f;
    round = 0;
}

void ResultChampionship::update(ResultContext *context, Control *control) {
    enum { FinishOrder, ShowPoints, Points, ShowStandings, Standings };
    RaceResultBase::update(context, control);
    if (!active)
        return;
    fillFinishers(context);
    if (window.finished()) {
        int skip;
        if (control->pressed() & 0x40) skip = 1;
        else skip = 0;
        switch (round) {
        case ShowPoints: {
            ++round;
            int count = rowCount(context);
            remaining = 10.0f;
            window.open(count, 1, 0.0f);
            fillRaceResultEntries(this, context);
            window.show();
            RaceDatabaseView *event = static_cast<ChampionshipResultContext *>(context)->event;
            for (int i = 0; i < count; ++i)
                window.setPoints(i, racePoints(event, i));
            window.select(findPosition(context));
            break;
        }
        case FinishOrder:
        case Points:
            if (waiting) remaining -= 1.0f / VideoFrameRate;
            if (skip || remaining < 0.0f) {
                ++round;
                window.exitAfter(0.5f);
            }
            break;
        case ShowStandings: {
            ++round;
            int count = rowCount(context);
            waiting = 1;
            remaining = 15.0f;
            window.open(count, 2, 0.0f);
            window.show();
            rankByPoints(context);
            int selected = 0;
            int row = 0;
            for (ResultRank *rank = firstRank; rank; rank = rank->next, ++row) {
                const char *model = static_cast<RankedChampionshipCar *>(rank->entry)->spec.modelId();
                const char *spec = static_cast<RankedChampionshipCar *>(rank->entry)->spec.specLabel();
                window.setName(row, model, spec);
                window.setIcon(row, rank->entry->carIndex);
                window.setPoints(row, rank->points);
                if (rank->entry->carIndex == carIndex) selected = row;
            }
            window.select(selected);
            break;
        }
        case Standings:
            if (skip || expired())
                post__14RaceEventQueueiii(static_cast<ChampionshipResultContext *>(context)->queue, 1, 0, 0);
            break;
        }
    }
    window.update();
}

int ResultChampionship::expired() {
    remaining -= resultFrame;
    if (remaining < 0.0f)
        return 1;
    return 0;
}

extern "C" void fillRaceResultEntries(void *ownerPtr, ResultContext *context) {
    ResultChampionship *owner = reinterpret_cast<ResultChampionship *>(ownerPtr);
    ChampionshipEntryGroup *group = reinterpret_cast<ChampionshipResultRace *>(context)->entries;
    ChampionshipEntryRow *entry = group->leader;
    int row = 0;
    while (entry) {
        EntryCarSpec *spec = &entry->spec;
        const char *name = spec->modelId();
        const char *label = spec->specLabel();
        ResultWindow *panel = reinterpret_cast<ResultWindow *>(reinterpret_cast<unsigned char *>(owner) + 12);
        panel->setName(row, name, label);
        panel->setIcon(row++, entry->index);
        entry = entry->nextRank;
    }
}

// Adds this race's points to each finisher's total and lists the cars by the sum; ties keep finishing order.
void ResultChampionship::rankByPoints(ResultContext *context) {
    RaceDatabaseView *event = static_cast<ChampionshipResultContext *>(context)->event;
    firstRank = 0;
    int i = 0;
    for (Standing *car = context->standings->first; car; car = car->next) {
        ResultRank *rank = &ranks[i];
        int previous = static_cast<RankedChampionshipCar *>(car)->points;
        int points = previous + racePoints(event, i);
        rank->next = 0;
        rank->points = points;
        rank->entry = car;
        ResultRank *before = 0;
        ResultRank *after;
        for (after = firstRank; after && after->points >= points; after = after->next)
            before = after;
        if (before) {
            before->next = rank;
            rank->next = after;
        } else {
            rank->next = firstRank;
            firstRank = rank;
        }
        i++;
    }
}

struct SeriesResults : ArcadeResults {
    unsigned char standings[84];
    int current, round;
    SeriesResults();
};

SeriesResults::SeriesResults() : current(0), round(0) {
    dispatch = reinterpret_cast<const int *>(ChampionshipResultDispatch);
}
