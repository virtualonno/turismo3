#include "core/race/race_event_ids.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/race_state_header.h"
#include "core/race/replay_events.h"
#include "core/race/driver_line.h"
#include <new>
#include "core/system/unit_arena_64.h"

static inline void copyRaceHeader(RaceStateHeader *out, const RaceStateHeader *in) {
    unsigned a = in->words[0], b = in->words[1], c = in->words[2];
    unsigned last = in->words[3];
    out->words[0] = a;
    out->words[1] = b;
    out->words[2] = c;
    out->words[3] = last;
}

void rebindCarParamsTables(CarParamsSub *params) {
    EngineParams *engine = &params->engine;
    engine->curve.x = engine->rpmRad;
    engine->curve.y = engine->torqueNm;
    params->steerCurves[0].table.x = params->steerCurves[0].x;
    params->steerCurves[0].table.y = params->steerCurves[0].y;
    params->steerCurves[1].table.x = params->steerCurves[1].x;
    params->steerCurves[1].table.y = params->steerCurves[1].y;
    params->steerCurves[2].table.x = params->steerCurves[2].x;
    params->steerCurves[2].table.y = params->steerCurves[2].y;
    unsigned int i;
    for (i = 0; i < 6; ++i) {
        TireSurfaceParams *tire = &params->tireSurfaces[i];
        tire->lateralCurve.x = tire->lateralX;
        tire->lateralCurve.y = tire->lateralY;
        tire->longitudinalCurve.x = tire->longitudinalX;
        tire->longitudinalCurve.y = tire->longitudinalY;
        tire->resistanceCurve.x = tire->forceX;
        tire->resistanceCurve.y = tire->resistanceY;
        tire->gripCurve.x = tire->forceX;
        tire->gripCurve.y = tire->gripY;
        tire->lastCurve.x = tire->lastX;
        tire->lastCurve.y = tire->lastY;
    }
    for (i = 0; i < 2; ++i) {
        params->aeroTables[i].x = params->aeroX[i];
        params->aeroTables[i].y = params->aeroY[i];
    }
}

extern "C" {

void saveRaceHeader(const RaceStateHeader *state, RaceStateHeader *out) { copyRaceHeader(out, state); }

void restoreRaceHeader(RaceStateHeader *state, const RaceStateHeader *in) { copyRaceHeader(state, in); }

}

void copyCarReplay(CarReplayImage *image, const CarPhysics *car) {
    *image = *(const CarReplayImage *)car;
}

void restoreCarReplay(CarPhysics *car, const CarReplayImage *image) {
    RaceStateHeader header;
    saveRaceHeader((const RaceStateHeader *)car, &header);
    *(CarReplayImage *)car = *image;
    restoreRaceHeader((RaceStateHeader *)car, &header);
    rebindCarParamsTables(&car->params);
    ((DriverLine *)&car->control)->bind(car->conductor, car);
}
