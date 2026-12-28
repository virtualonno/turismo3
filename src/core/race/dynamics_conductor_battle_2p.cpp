#include "gt3/edition.h"
#include <new>
#include "gt3/compiler.h"
#define GT3_EMIT_RACE_DISPLAY_BASE_RTTI
#if !GT3_MULTIPLAYER_CONDUCTOR
#include "core/menu/operator_base.h"
#endif
#include "core/system/unit_arena_64.h"
#define GT3_BATTLE_2P_OWNER 1
#include "core/race/dynamics_conductor_modes.h"
#include "core/race/race_forward.h"
#include "core/race/battle_assist.h"
#include "core/race/pit_events.h"
#if !GT3_MULTIPLAYER_CONDUCTOR
#include "game/RaceLinkBattle.h"
#endif

extern int conductorIsLinkedCourse(unsigned);
int configureRaceAssist(unsigned char *limits, int mode);
void setPitRequest(CarPhysics *car, int request);

struct DriverLine;

extern "C" {
int configureBattle(void *out, int mode);
void advanceSectorHistory(DynamicsConductor *conductor);
void applyCarOptions(DynamicsConductor *race, int index, int *a, int *b, int *mode, int *second);
void refreshDriverLine(DriverLine *line);
void sendLapNotice(DynamicsConductor *control, int index, int lap, unsigned, unsigned time, int invalid);
void finishRaceLap(DynamicsConductor *race, int index, int lap, int, unsigned time, unsigned total, float, void *);
}

static inline int leaderFinished(CarPhysics *leader) {
    int finished = 1;
    if (!leader->state.isFinished) finished = 0;
    return finished;
}

DynamicsConductorBattle2P::DynamicsConductorBattle2P() {}

void setHandicapLimits(DynamicsConductor *race, int index, int *active, int *amount, int *out) {
#if !GT3_MULTIPLAYER_CONDUCTOR
    if (race->carCount != 2) return;
#endif
    int handicap = ((int *)race->race)[4];
    if (handicap) {
        int first, second;
        if (handicap > 0) {
            first = -handicap;
            if (first > -20) first = -20;
            second = -10;
        } else {
            second = handicap;
            if (second > -20) second = -20;
            first = -10;
        }
        *active = 1;
        if (index == 0) *amount = second;
        else *amount = first;
        race->queryLapLimit(index, active, amount, out);
    }
}

struct BattleRaceParamsView {
    int header[2];
    int parameters[4];
};

ee_u64 battle2pCourseMode(unsigned int conductor) {
    const BattleRaceParamsView *race =
        reinterpret_cast<const BattleRaceParamsView *>(reinterpret_cast<const DynamicsConductor *>(conductor)->race);
    return race->parameters[0];
}

extern "C" int battle2PSettings(RaceSettings **settings, void *out) {
#if GT3_MULTIPLAYER_CONDUCTOR
    return configureBattle(out, (*settings)->mode);
#else
    return configureBattle(out, (*settings)->mode ? 2 : 0);
#endif
}

int configureSplitAssist(DynamicsConductor *race, unsigned char *limits) {
    if (race->getCourseIndex() == 2) return 0;
#if GT3_MULTIPLAYER_CONDUCTOR
    return configureRaceAssist(limits, ((AssistOptions *)race->race)->enabled ? 2 : 0);
#else
    return configureRaceAssist(limits, ((AssistOptions *)race->race)->enabled);
#endif
}

extern "C" void finishBattleLap(DynamicsConductor *race, int index, int lap, int sector,
                                unsigned time, unsigned total, float dt, void *record) {
#if !GT3_MULTIPLAYER_CONDUCTOR
    RaceBase *mode = *reinterpret_cast<RaceBase **>(reinterpret_cast<char *>(race->race) + 60);
    if (dynamic_cast<RaceLinkBattle *>(mode)) {
        finishRaceLap(race, index, lap, sector, time, total, dt, record);
        return;
    }
#endif
    CarPhysics *car = race->carAt(index);
    CarStateSub *state = &car->state;
    sendLapNotice(race, index, lap, time, total, car->state.lapInvalidFlags);
    int laps = race->v30();
    int finish = 0;
    if (leaderFinished(race->carAt(race->carInPosition(0)))) finish = 1;
    if (laps && lap == laps) finish = 1;
    if (finish) {
        PitRaceEvents::post(race->race, 5, index, 2);
        setPitRequest(race->carAt(index), 3);
        for (int i = 0; i < race->carCount; ++i) {
            CarPhysics *other = race->carAt(i);
            CarStateSub *s = &other->state;
            if (i != index && !s->driverKind) {
                s->driverKind = 2;
                refreshDriverLine((DriverLine *)&other->control);
            }
        }
    }
    car->clearFrameFlags();
    state->lapStartTime = time;
}

extern "C" int battle2PModeAllowed(DynamicsConductor *race) {
    int linked = conductorIsLinkedCourse((unsigned)race);
    if (linked == 0) {
        return 0;
    } else if (linked > 0) {
        return 0;
    } else {
        return 0;
    }
}

extern "C" void GT3_BATTLE_EMPTY_HOOK_NAME(void) {
}

GT3_DEFINE_BATTLE_ADVANCE()

extern "C" void battle2PRecordSector(DynamicsConductor *race, int car, int lap, int sector, unsigned time) {
    race->recordSectorTime(car, lap, sector, time);
}

extern "C" void battle2PUpdatePits(DynamicsConductor *race) {
    race->updatePits();
}

ee_u64 battle2pFinishFlag(unsigned int conductor) {
    return reinterpret_cast<const DynamicsConductor *>(conductor)->limits.battleFinishFlag;
}

extern "C" void battle2POptions(DynamicsConductor *race, int index, int *a, int *b, int *c, int *d) {
    applyCarOptions(race, index, a, b, c, d);
}

#define GT3_BATTLE_2P_JP_EMIT 1
#include "core/race/dynamics_conductor_modes.h"
#if !GT3_MULTIPLAYER_CONDUCTOR
#include "core/hud/race_display_types.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"
#define GT3_EMIT_RACE_BATTLE_RTTI 1
#define GT3_EMIT_RACE_BATTLE_8_FIRST 1
#include "game/RaceBase.h"
#include "core/race/link_battle_info.h"
#endif
