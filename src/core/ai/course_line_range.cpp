#include "core/ai/course_line.h"
#include "core/race/race_course.h"
#include <new>
#include "core/system/unit_arena_64.h"

int isInMainRunLineRange(CourseLineAccessor *self, float dist, int margin) {
    RunLine *line = self->courseLines->lines[4];
    int count;
    if (line == 0 || (count = line->count) < 6) {
        return 0;
    }
    RunPoint *pts = line->points;
    float totalLen = self->course->length();
    if (dist < totalLen * 0.5f) {
        dist += totalLen;
    }
    if (pts[margin + 1].dist < dist && dist < pts[(count - 2) - margin].dist) {
        return 1;
    }
    return 0;
}
