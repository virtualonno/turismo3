#include <new>
#include "core/race/car_physics.h"
#include "core/system/video_mode.h"
#include "core/system/unit_arena_64.h"

struct PitMessageInfo {
    int type, duration;
};
// Messages without a duration stay until another replaces them.
enum { twoSeconds = 2 * VideoFrameRate };
PitMessageInfo pitMessages[] = {
    { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 5, 0 }, { 6, twoSeconds },
    { 7, twoSeconds }, { 8, twoSeconds }, { 9, twoSeconds }, { 10, 0 }, { 11, 0 },
    { 12, twoSeconds }, { 13, 255 }, { 14, 255 }, { 15, 0 },
};

void CarPhysics::tickPitMessage() {
    CarStateSub *s = &state;
    if (s->pitMessageTimer != 0 && s->pitMessageTimer != 255)
        --s->pitMessageTimer;
}

void CarPhysics::setPitMessage(int message) {
    CarStateSub *s = &state;
    int duration = pitMessages[message].duration;
    if (duration || !s->pitMessageTimer) {
        s->pitMessage = message;
        s->pitMessageTimer = duration;
    }
}
