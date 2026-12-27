#include "core/hud/race_message_clear.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/solitaire_layout.h"
#define GT3_NO_RACE_MESSAGE_CLEAR
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include <new>

struct MapCar;

extern "C" {

int mapCarStatus(MapCar *map) {
    CarPhysics *car = (CarPhysics *)map;
    CarStateSub *state = &car->state;
    if (!state->isAiEntry) return 3;
    RaceFreeRun *race = (RaceFreeRun *)car->raceSession;
#if GT3_EXTENDED_PHYSICS
    if (!race->isPlayback && !*(int *)((char *)race->ghostManager + solitaireStatusOffset)) return 1;
#else
    if (!*(int *)((char *)race->ghostManager + solitaireStatusOffset)) return 1;
#endif
    if (state->driverKind == 1 || state->pitState == 1) return 0;
    return 2;
}

void resetMapCarSurfaces(MapCar *map) {
    if (mapCarStatus(map) == 3) return;
    CarStateSub *state = &((CarPhysics *)map)->state;
    WheelState *wheel = state->wheels;
    for (int i = 3; i >= 0; --i, ++wheel) {
        wheel->repairState = 0;
        wheel->surfaceScaleX = 0.0f;
        wheel->surfaceScaleY = 1.0f;
    }
    state->engineLoadLevel = 0;
    state->turboWhineLevel = 0;
    state->chassisMotionLevel = 0;
}

}
