#include "core/race/race_course.h"
#include <new>
#include "core/system/unit_arena_64.h"

// Which surface types count as off the track.
int offTrackSurface[16] = { 0, 0, 1, 1, 1, 0, 1 };

int CourseContact::surfaceType() {
    if (!(secondary & 2)) {
        return attribute;
    }
    int type = attribute;
    switch (type) {
    case 0:
    case 7:
        type = 12;
        break;
    case 1:
        type = 13;
        break;
    case 9:
        type = 14;
        break;
    }
    return type;
}

int CourseContact::offTrack() {
    return offTrackSurface[attribute];
}
