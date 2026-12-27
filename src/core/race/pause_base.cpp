#include "core/system/video_mode.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/hud/race_display_types.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include "game/PauseBase.h"

PauseBase::PauseBase() : elapsedFrames(0), timeoutFrames(0) {}

PauseBase::~PauseBase() {}

void PauseBase::setTimeout(int seconds) {
    timeoutFrames = seconds * VideoFrameRate;
}

int PauseBase::update(Control *control, RaceOrganization *organization) {
    return PauseContinue;
}

void PauseBase::draw(Surface *surface) {}

int PauseBase::tickTimeout() {
    return timeoutFrames && ++elapsedFrames > timeoutFrames;
}

void PauseBase::restartTimeout() {
    elapsedFrames = 0;
}

void PauseBase::reset() {}
