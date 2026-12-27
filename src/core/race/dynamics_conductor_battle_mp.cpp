#include "gt3/edition.h"
#if GT3_MULTIPLAYER_CONDUCTOR
#include "gt3/compiler.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/dynamics_conductor_modes.h"
#include "core/race/race_forward.h"
#include "core/race/battle_assist.h"
#include "core/race/gap_compensation.h"

extern int conductorIsLinkedCourse(unsigned);
int configureRaceAssist(unsigned char *limits, int mode);
float compensateCar(DynamicsConductor *race, CarStateSub *a, CarStateSub *b, float scale);

extern "C" {
int configureBattle(void *, int);
void advanceSectorHistory(DynamicsConductor *);
void applyCarOptions(DynamicsConductor *, int, int *, int *, int *, int *);
}

DynamicsConductorBattleMP::DynamicsConductorBattleMP() {}

ee_u64 battleMpCourseMode(unsigned int param_0) {
    return (int)*(unsigned int *)(*(unsigned char **)(unsigned char *)(unsigned int)param_0 + 8);
}

extern "C" int battleMPSettings(RaceSettings **settings, void *out) {
    return configureBattle(out, (*settings)->mode);
}

int configureMultiplayerAssist(DynamicsConductor *race, unsigned char *limits) {
    if (race->getCourseIndex() == 2) return 0;
    return configureRaceAssist(limits, ((AssistOptions *)race->race)->enabled ? 2 : 0);
}

float compensateMultiplayerCar(DynamicsConductor *race, CarStateSub *a, CarStateSub *b, float scale) {
    float factor = compensateCar(race, a, b, scale);
    if (!sharedBoostCap) {
        GapCompensation *settings = &((RaceGapState *)race)->settings;
        float maximum = settings->boost + 1.0f;
        if (factor <= maximum) return factor;
        factor = maximum;
        b->timeScale = factor * settings->scale;
    }
    return factor;
}

extern "C" int battleMPModeAllowed(DynamicsConductor *race) {
    int linked = conductorIsLinkedCourse((unsigned)race);
    if (linked == 0) {
        return 0;
    } else if (linked > 0) {
        return 0;
    } else {
        return 0;
    }
}

extern "C" void battleMpEmptyHook(void) {
}

void DynamicsConductorBattleMP::v01() {
    advanceSectorHistory(this);
}

extern "C" void battleMPRecordSector(DynamicsConductor *race, int car, int lap, int sector, unsigned time) {
    race->recordSectorTime(car, lap, sector, time);
}

extern "C" void battleMPUpdatePits(DynamicsConductor *race) {
    race->updatePits();
}

ee_u64 battleMpFinishFlag(unsigned int param_0) {
    return *(unsigned char *)(unsigned char *)(param_0 + 0xe362);
}

extern "C" void battleMPOptions(DynamicsConductor *race, int index, int *a, int *b, int *c, int *d) {
    applyCarOptions(race, index, a, b, c, d);
}
#endif
