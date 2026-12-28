#include "core/race/dynamics_conductor.h"
#include "core/ai/course_line.h"
#include "core/graphics/scene_light.h"
#include "core/race/r5900_math.h"
#include <new>
#include "core/system/unit_arena_64.h"

float sceneAtan2(float y, float x);

struct SurfaceSample {
    CourseContact contact;
    unsigned char reserved[12];
    float x, y, z;
};

int sampleCourseHint(RaceCourse *course, int hint, float x, float y) {
    SurfaceSample s;
    s.x = x;
    s.y = y;
    s.z = 100.0f;
    s.contact.x = x;
    s.contact.y = 100.0f;
    s.contact.z = -y;
    s.contact.hint = hint;
    course->sample(&s.contact);
    if (s.contact.missed) return -1;
    return s.contact.hint;
}

int traceRunLineHint(RaceCourse *course, RunPoint *points, int index, int hint, int kind) {
    int previous = index - 1;
    RunPoint *from = &points[previous];
    RunPoint *to = &points[index];
    float x0 = from->x, y0 = from->z;
    float x1 = to->x, y1 = to->z;
    if (from->type == 0) {
        float dx = x1 - x0;
        float dy = y1 - y0;
        int steps = (int)(eeSqrtf(dx * dx + dy * dy) / 10.0f);
        if (steps == 0) steps = 1;
        for (int i = 1; i <= steps; ++i) {
            float t = (float)i / (float)steps;
            hint = sampleCourseHint(course, hint, x0 + t * dx, y0 + t * dy);
        }
    } else {
        float angle = from->angle;
        float c = -raceCosine(angle);
        float s = raceSine(angle);
        float radius = from->radius;
        float centerX = x0 - s * radius;
        float centerY = y0 + c * radius;
        float start = sceneAtan2(centerX - x0, y0 - centerY);
        float end = sceneAtan2(centerX - x1, y1 - centerY);
        int steps;
        if (radius > 0.0f) {
            from->type = 1;
            if (end < start) end += 6.2831853f;
            steps = (int)((end - start) / 0.17453292f);
            if (steps == 0) steps = 1;
        } else {
            from->type = 2;
            radius = -radius;
            if (start < end) start += 6.2831853f;
            steps = (int)((start - end) / 0.17453292f);
            if (steps == 0) steps = 1;
        }
        if (kind == 5) points[previous].type = 1;
        for (int i = 1; i <= steps; ++i) {
            float a = start + (float)i / (float)steps * (end - start);
            hint = sampleCourseHint(course, hint, centerX - raceCosine(a) * radius, centerY + raceSine(a) * radius);
        }
    }
    return hint;
}

float sampleCourseHeight(RaceCourse *course, float x, float y, float z, int *hint, int *missed) {
    SurfaceSample s;
    s.x = x;
    s.y = y;
    s.z = z;
    s.contact.x = x;
    s.contact.y = z;
    s.contact.z = -y;
    s.contact.hint = *hint;
    course->sample(&s.contact);
    *missed = s.contact.missed;
    if (!*missed) {
        *hint = s.contact.hint;
        return s.contact.height;
    }
    return 0.0f;
}

int sampleCourseSlope(RaceCourse *course, float x, float y, float heading, float *height, float *pitch, float *roll, int *surface, int *material, int *flag, int hintSeed) {
    SurfaceSample s;
    int hint = hintSeed;
    s.x = x;
    s.y = y;
    s.z = 100.0f;
    s.contact.x = x;
    s.contact.y = 100.0f;
    s.contact.z = -y;
    s.contact.hint = hint;
    course->sample(&s.contact);
    hint = s.contact.hint;
    *pitch = *roll = 0.0f;
    if (s.contact.missed) {
        *flag = 0;
        *surface = 0;
        *height = 0.0f;
        *material = 0;
        return 0;
    }
    float center = s.contact.height;
    *height = center;
    *flag = s.contact.secondary & 1;
    *surface = s.contact.surfaceType();
    *material = s.contact.reserved;
    float c = raceCosine(heading) * 0.5f;
    float d = raceSine(heading) * 0.5f;
    int missed0, missed1, missed2, missed3;
    float h0 = sampleCourseHeight(course, x - c, y + d, 100.0f, &hint, &missed0);
    float h1 = sampleCourseHeight(course, x + c, y - d, 100.0f, &hint, &missed1);
    float h2 = sampleCourseHeight(course, x - d, y - c, 100.0f, &hint, &missed2);
    float h3 = sampleCourseHeight(course, x + d, y + c, 100.0f, &hint, &missed3);
    if (missed0 && missed1) return 0;
    if (missed2 && missed3) return 0;
    if (missed0) *pitch = sceneAtan2(center - h1, 0.5f);
    else if (missed1) *pitch = sceneAtan2(h0 - center, 0.5f);
    else *pitch = sceneAtan2(h0 - h1, 1.0f);
    if (missed2) *roll = sceneAtan2(center - h3, 0.5f);
    else if (missed3) *roll = sceneAtan2(h2 - center, 0.5f);
    else *roll = sceneAtan2(h2 - h3, 1.0f);
    return 1;
}

int selectCourseLine(CourseLineAccessor *self, int lineId);
int evalRunLinePos(CourseLineAccessor *self, int lineIdx, int hintIdx, float dist, float *outX, float *outZ, float *outY);

int findCourseHeight(CourseLineAccessor *line, int *outHint, float *outHeight, float x, float y) {
    int index = selectCourseLine(line, 6);
    if (index == -1) return 0;
    RunLine *run = line->courseLines->lines[index];
    RunPoint *points = run->points;
    for (int i = run->count - 1; i >= 0; --i) {
        int hint = points[i].side;
        int missed;
        float height = sampleCourseHeight(line->course, x, y, 100.0f, &hint, &missed);
        if (!missed) {
            *outHeight = height;
            *outHint = hint;
            return 1;
        }
    }
    return 0;
}

/* The lines in the order they are prepared. Line 4 takes its first hint from line 6, or from
   line 1 or 2 when that one is missing, so those come before it. */
static unsigned char courseLineOrder[8] = { 6, 0, 1, 2, 5, 3, 4, 7 };

/* Turns a loaded line file into pointers and floats once, then places every point on the
   course: its section hint, its distance along the lap and the slope of the road there. */
int CourseLineAccessor::prepare() {
    int loaded = 0;
    int i;
    float length = course->length();
    if (courseLines->size > 0) {
        loaded = 1;
        courseLines->size = -courseLines->size;
    }
    if (loaded) {
        for (i = 0; i < 8; ++i) {
            int kind = courseLineOrder[i];
            int offset = (int)courseLines->lines[kind];
            if (offset) {
                RunLine *line = (RunLine *)((char *)courseLines + offset);
                courseLines->lines[kind] = line;
                if (line->count == 0) courseLines->lines[kind] = 0;
            }
        }
    }
    int hinted = 0;
    for (i = 0; i < 8; ++i) {
        RunLine *line = courseLines->lines[courseLineOrder[i]];
        if (line) {
            int count = line->count;
            RunPoint *points = line->points;
            for (int j = 0; j < count; ++j) {
                if (points[j].side) {
                    hinted = 1;
                    break;
                }
                if (hinted == 1) break;
            }
            if (hinted == 1) break;
        }
    }
    for (i = 0; i < 8; ++i) {
        int kind = courseLineOrder[i];
        /* One variable holds the table entry, then the point index. */
        int j = (int)courseLines->lines[kind];
        if (!j) continue;
        RunLine *line = (RunLine *)j;
        RunPoint *points = line->points;
        int count = line->count;
        int wrapped = 0;
        int hint = -1;
        for (j = 0; j < count; ++j) {
            if (loaded) {
                points[j].x = -(float)*(int *)&points[j].x / 4096.0f;
                points[j].radius = (float)*(int *)&points[j].radius / 4096.0f;
                points[j].z = -(float)*(int *)&points[j].z / 4096.0f;
                points[j].angle = (float)*(int *)&points[j].angle * 6.2831853f / 4096.0f + 3.1415927f;
            }
            float at[3];
            at[0] = points[j].x;
            at[1] = points[j].z;
            at[2] = 100.0f;
            float x = at[0];
            float z = at[1];
            if (hinted) {
                hint = points[j].side;
            } else {
                if (kind != 4 && j != 0) {
                    hint = traceRunLineHint(course, points, j, hint, kind);
                } else if (kind == 4 && j == 0) {
                    float height;
                    findCourseHeight(this, &hint, &height, x, z);
                } else {
                    hint = sampleCourseHint(course, hint, x, z);
                }
                points[j].side = hint;
            }
            CoursePosition position;
            position.x = at[0];
            position.y = at[2];
            position.z = -at[1];
            position.hint = hint;
            points[j].dist = course->project(&position);
            points[j].y = 0.0f;
            points[j].dirX = 0.0f;
            points[j].dirZ = 0.0f;
            points[j].surface = 0;
            points[j].material = 0;
            if (kind != 5) {
                float height, pitch, roll;
                int surface, material, flag;
                if (sampleCourseSlope(course, points[j].x, points[j].z, points[j].angle, &height, &pitch, &roll, &surface, &material, &flag, hint)) {
                    points[j].y = height;
                    points[j].dirX = pitch;
                    points[j].dirZ = roll;
                    points[j].surface = surface;
                    points[j].material = material;
                }
            }
            if (kind == 4) {
                if (points[j].dist < length * 0.5f) wrapped = 1;
                if (wrapped == 1) points[j].dist += length;
            }
        }
    }
    return 1;
}

float findRunLineEntry(CourseLineAccessor *line, float distance, float limit) {
    int index = selectCourseLine(line, 6);
    if (index == -1) return distance;
    RunLine *run = line->courseLines->lines[index];
    int count = run->count;
    RunPoint *points = run->points;
    float end = line->course->length() + distance;
    for (int i = count - 1; i >= 0; --i) {
        int prev = i - 1;
        if (prev < 0) prev += count;
        int before = points[prev].type;
        int current = points[i].type;
        if (before && (points[prev].radius > limit || points[prev].radius < -limit)) before = 0;
        if (current && (points[i].radius > limit || points[i].radius < -limit)) current = 0;
        if (!before && current && !(end < points[i].dist))
            return points[i].dist - line->course->length();
    }
    return distance;
}

extern "C" int findCourseLineSpan(CourseLineAccessor *accessor, int mode, int *outHint, float *outX, float *outY, float *outHeight, float *outAngle, float distance, int fromEnd) {
    float length = accessor->course->length();
    int index = selectCourseLine(accessor, mode);
    if (index == -1) return 0;
    RunLine *run = accessor->courseLines->lines[index];
    int count = run->count;
    RunPoint *points = run->points;
    if (fromEnd) {
        float last = points[count - 1].dist - length;
        if (distance < last) distance = last;
    }
    float x, y, z, aheadX, aheadY, aheadZ;
    int hint, missed;
    while (distance < 0.0f) distance += length;
    while (distance >= length) distance -= length;
    int found = count - 1;
    for (missed = 0; missed < count; ++missed) {
        if (distance <= points[missed].dist) {
            found = missed;
            break;
        }
    }
    evalRunLinePos(accessor, index, found, distance, &x, &y, &z);
    evalRunLinePos(accessor, index, found, distance + 10.0f, &aheadX, &aheadY, &aheadZ);
    hint = points[found].side;
    *outX = x;
    *outY = y;
    *outHeight = sampleCourseHeight(accessor->course, x, y, z, &hint, &missed);
    if (missed) {
        int retry = -1;
        z += 1.0f;
        *outHeight = sampleCourseHeight(accessor->course, x, y, z, &retry, &missed);
        if (!missed) hint = retry;
    }
    *outAngle = sceneAtan2(-aheadX + x, aheadY - y);
    *outHint = hint;
    return 1;
}

struct SamplingCourseDataView {
    CourseData *data;
};

void initializeCourseLines(CourseLineAccessor *accessor, RaceCourse *course) {
    accessor->course = course;
    accessor->courseLines = reinterpret_cast<CourseLines *>(reinterpret_cast<const SamplingCourseDataView *>(course)->data->lights);
    accessor->prepare();
    accessor->active = 1;
    if (!accessor->courseLines->lines[3] || !accessor->courseLines->lines[4]) accessor->active = 0;
}
