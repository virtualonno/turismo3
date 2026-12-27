#include "core/ai/course_line.h"
#include <new>
#include "core/system/unit_arena_64.h"

static signed char s_linePriority[8][6] = {
    { -1, -1, -1, -1 },
    {  1,  6,  2, -1 },
    {  2,  6,  1, -1 },
    {  3, -1, -1, -1 },
    {  4, -1, -1, -1 },
    { -1, -1, -1, -1 },
    {  6,  1,  2, -1 },
    {  7,  6, -1, -1 },
};

int selectCourseLine(CourseLineAccessor *self, int lineId) {
    if ((unsigned int)lineId >= 8) {
        lineId = 6;
    }
    if (self->courseLines == 0) {
        return -1;
    }
    const signed char *row = s_linePriority[lineId];
    for (int i = 0; i < 6; i++, row++) {
        int cand = *row;
        if (cand == -1) {
            break;
        }
        if (self->courseLines->lines[cand] != 0) {
            return cand;
        }
    }
    return -1;
}

int selectAltLineRight(CourseLines *cl, int mode) {
    if (mode == 1 || mode == 6) {
        if (cl->lines[2] != 0) {
            return 2;
        }
    }
    return -1;
}

int selectAltLineLeft(CourseLines *cl, int mode) {
    if (mode == 2 || mode == 6) {
        if (cl->lines[1] != 0) {
            return 1;
        }
    }
    return -1;
}

int selectPassLineA(CourseLineAccessor *self, int mode, int posIdx, float dist) {
    if (isOnAltLineActive(self, posIdx, dist) == 0) {
        return selectAltLineRight(self->courseLines, mode);
    }
    return selectAltLineLeft(self->courseLines, mode);
}

int selectPassLineB(CourseLineAccessor *self, int mode, int posIdx, float dist) {
    if (isOnAltLineActive(self, posIdx, dist) == 0) {
        return selectAltLineLeft(self->courseLines, mode);
    }
    return selectAltLineRight(self->courseLines, mode);
}
