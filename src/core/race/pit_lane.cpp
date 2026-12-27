#include "core/race/dynamics_conductor.h"
#include "core/ai/course_line.h"
#include "core/graphics/scene_light.h"
#include <new>
#include "core/system/unit_arena_64.h"

int PitLane::boxIndex(int index) {
    PitPoints *points = layout->points;
    if (!points) {
        return 0;
    }
    int offset = index + 4;
    return points->count - offset;
}

float PitLane::pointDistance(int index) {
    PitPoints *points = layout->points;
    int count = points->count;
    index = index < 0 ? index + count : index;
    return points->points[index].distance;
}

float PitLane::boxDistance(int index) {
    return layout->points->points[index].distance;
}

float PitLane::boxValue(int index) {
    return layout->points->points[index].value;
}

void getReverseRunPointInfo(CourseLineAccessor *accessor, int idx, float *outPos, float *outDir, int *outSide) {
    // PitLayout::points is courseLines->lines[4] at offset 0x18.
    int rev = ((PitLane *)accessor)->boxIndex(idx);
    RunPoint *pt = &accessor->courseLines->lines[4]->points[rev];
    outPos[0] = pt->x;
    outPos[1] = pt->z;
    outPos[2] = pt->y;
    outDir[0] = pt->dirX;
    outDir[1] = pt->dirZ;
    outDir[2] = pt->angle;
    *outSide = pt->side;
    outPos[0] -= 0.5f * raceCosine(outDir[2]);
    outPos[1] += 0.5f * raceSine(outDir[2]);
}
