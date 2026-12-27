#ifndef CORE_RACE_COURSE_WALL_H
#define CORE_RACE_COURSE_WALL_H

#include "gt3/edition.h"

// The Japanese build omits the zero-length guard when tracing the pit surface.
enum { guardPitWallNormal = GT3_EXTENDED_PHYSICS };

/* One corner of a course wall. Corners are stored in order; a loop's last
   corner links back to its first (negative) and its first to its last. */
struct CourseWallPoint {
    float x, y, z;
    short link;
    unsigned short flags;

    const CourseWallPoint *next() const {
        const CourseWallPoint *point = this + 1;
        if (link < 0) point += link;
        return point;
    }

    const CourseWallPoint *previous() const {
        const CourseWallPoint *point = this - 1;
        if (link > 0) point += link;
        return point;
    }
};

#endif
