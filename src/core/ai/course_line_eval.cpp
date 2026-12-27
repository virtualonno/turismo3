#include "core/ai/course_line.h"
#include "core/race/race_course.h"
#include "core/graphics/scene_light.h"
#include <new>
#include "core/system/unit_arena_64.h"

float sceneAtan2(float y, float x);

int findRunLineSegment(CourseLines *cl, int lineIdx, int hintIdx, float dist, int *outNext, int *outPrev) {
    RunLine *line = cl->lines[lineIdx];
    RunPoint *pts = line->points;
    int count = line->count;
    if (dist < pts[0].dist) {
        *outPrev = count - 1;
        *outNext = 0;
        return 1;
    }
    if (pts[count - 1].dist <= dist) {
        *outPrev = count - 1;
        *outNext = 0;
        return 2;
    }
    for (int i = 0; i <= count; i++) {
        if ((i & 1) == 0) {
            hintIdx -= i;
        } else {
            hintIdx += i;
        }
        int idx = hintIdx;
        if (idx < 0) {
            idx += count;
        } else if (idx >= count) {
            idx -= count;
        }
        if (idx != 0) {
            int prev = idx - 1;
            if (prev < 0) {
                prev += count;
            }
            if (pts[prev].dist <= dist && dist < pts[idx].dist) {
                *outPrev = prev;
                *outNext = idx;
                return 3;
            }
        }
    }
    return 0;
}

int evalRunLinePos(CourseLineAccessor *self, int lineIdx, int hintIdx, float dist, float *outX, float *outZ, float *outY) {
    float t = 0.0f;
    float totalLen = self->course->length();
    CourseLines *cl = self->courseLines;
    RunPoint *pts = cl->lines[lineIdx]->points;
    int nextIdx = 0;
    int prevIdx = 0;
    if (dist < t) {
        dist += totalLen;
    } else if (totalLen <= dist) {
        dist -= totalLen;
    }
    float num;
    float den;
    switch (findRunLineSegment(cl, lineIdx, hintIdx, dist, &nextIdx, &prevIdx)) {
    case 1:
        num = (dist + totalLen) - pts[prevIdx].dist;
        den = (pts[nextIdx].dist + totalLen) - pts[prevIdx].dist;
        break;
    case 2:
        num = dist - pts[prevIdx].dist;
        den = (pts[nextIdx].dist + totalLen) - pts[prevIdx].dist;
        break;
    case 3:
        num = dist - pts[prevIdx].dist;
        den = pts[nextIdx].dist - pts[prevIdx].dist;
        break;
    default:
        return -1;
    }
    t = num / den;
    float x0 = pts[prevIdx].x;
    float z0 = pts[prevIdx].z;
    float x1 = pts[nextIdx].x;
    float z1 = pts[nextIdx].z;
    if (pts[prevIdx].type == 0) {
        *outX = t * (x1 - x0) + x0;
        *outZ = t * (z1 - z0) + z0;
    } else {
        float ang = pts[prevIdx].angle;
        float negZ = -raceCosine(ang);
        float radialX = raceSine(ang);
        float rad = pts[prevIdx].radius;
        float cx = x0 - radialX * rad;
        float cz = z0 + negZ * rad;
        float angle0 = sceneAtan2(cx - x0, z0 - cz);
        float angle1 = sceneAtan2(cx - x1, z1 - cz);
        if (0.0f < rad) {
            if (angle1 < angle0) {
                angle1 += 6.2831854820251465f;
            }
        } else {
            if (angle0 < angle1) {
                angle0 += 6.2831854820251465f;
            }
            rad = -rad;
        }
        float a = angle0 + t * (angle1 - angle0);
        *outX = cx - raceCosine(a) * rad;
        *outZ = cz + raceSine(a) * rad;
    }
    float y0 = pts[prevIdx].y;
    *outY = t * (pts[nextIdx].y - y0) + y0;
    return prevIdx;
}

int sampleCourseLinePos(CourseLineAccessor *accessor, int lineIdx, int hintIdx, float dist, float *outX, float *outZ, float *outY) {
    float totalLen = accessor->course->length();
    RunLine *line = accessor->courseLines->lines[lineIdx];
    int count = line->count;
    RunPoint *pts = line->points;
    float t = 0.0f;
    int nextIdx = 0;
    int prevIdx = 0;
    if (dist < 0.0f) {
        dist += totalLen;
    } else if (totalLen <= dist) {
        dist -= totalLen;
    }
    if (dist < totalLen * 0.5f) {
        dist += totalLen;
    }
    if (dist < pts[0].dist) {
        return -1;
    }
    if (pts[count - 1].dist <= dist) {
        return -1;
    }
    for (int i = 0; i < count - 1; i++) {
        prevIdx = i;
        nextIdx = i + 1;
        if (pts[i].dist <= dist && dist < pts[nextIdx].dist) {
            t = (dist - pts[i].dist) / (pts[nextIdx].dist - pts[i].dist);
            break;
        }
    }
    float x0 = pts[prevIdx].x;
    float z0 = pts[prevIdx].z;
    float x1 = pts[nextIdx].x;
    float z1 = pts[nextIdx].z;
    *outX = t * (x1 - x0) + x0;
    *outZ = t * (z1 - z0) + z0;
    float y0 = pts[prevIdx].y;
    *outY = t * (pts[nextIdx].y - y0) + y0;
    return prevIdx;
}

int isOnAltLineActive(CourseLineAccessor *self, int posIdx, float dist) {
    RunLine *pitLine = self->courseLines->lines[5];
    if (pitLine == 0) {
        return 0;
    }
    int hint = (posIdx <= pitLine->count) ? posIdx : 0;
    int nextIdx;
    int prevIdx;
    if (findRunLineSegment(self->courseLines, 5, hint, dist, &nextIdx, &prevIdx) == 0) {
        return 0;
    }
    return self->courseLines->lines[5]->points[prevIdx].type != 0;
}
