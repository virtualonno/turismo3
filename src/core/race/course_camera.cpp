#include "core/race/race_course.h"

template <class T>
static inline void rebase(T *&pointer, int delta) {
    pointer = (T *)((char *)pointer + delta);
}

float CameraCurve::evaluate(float position) {
    int low = 0;
    int high = count;
    while (low < high) {
        int middle = (low + high) >> 1;
        if (position < keys[middle].position) {
            high = middle;
        } else {
            low = middle + 1;
        }
    }
    int index = low - 1;
    high = count - 1;
    if (index >= high) {
        index = high - 1;
    }
    CameraKey *key = &keys[index];
    CameraKey *next = &keys[index + 1];
    return (next->value - key->value) * (position - key->position) / (next->position - key->position) + key->value;
}

void CourseCamera::relocate(int delta) {
    rebase(curves[0], delta);
    rebase(curves[1], delta);
    rebase(curves[2], delta);
    rebase(curves[3], delta);
    rebase(curves[4], delta);
    rebase(curves[5], delta);
    rebase(curves[6], delta);
    rebase(curves[7], delta);
    rebase(curves[8], delta);
    rebase(curves[9], delta);
    rebase(curves[10], delta);
    rebase(curves[11], delta);
    rebase(curves[12], delta);
}

void CourseCameraTable::relocate() {
    unsigned int i;
    int delta = (char *)this - (char *)base;
    rebase(entries, delta);
    rebase(secondary, delta);
    rebase(ranges, delta);
    base = this;
    for (i = 0; i < count; ++i) {
        entries[i].relocate(delta);
    }
    for (i = 0; i < secondaryCount; ++i) {
        secondary[i].relocate(delta);
    }
}

float CourseCameraTable::period() {
    int first = (int)(entries[0].start / lapLength);
    int last = (int)(totalLength / lapLength) - 1;
    return lapLength * (last - first);
}

int CourseCameraTable::span() {
    int first = (int)(entries[0].start / lapLength);
    int last = (int)(totalLength / lapLength) - 1;
    int laps = last - first;
    return laps > 0 ? laps : 1;
}

float CourseCameraTable::wrap(float position) {
    if (position < 0.0f || position < totalLength) {
        return position;
    }
    float interval = period();
    // The original divides the period by the position, not the reverse.
    return position - interval * (int)(interval / position);
}

int CourseCameraTable::find(float position) {
    if (position < entries[0].start) {
        return -1;
    }
    int low = 0;
    int high = count;
    while (low < high) {
        int middle = (low + high) >> 1;
        if (position < entries[middle].start) {
            high = middle;
        } else {
            low = middle + 1;
        }
    }
    return low - 1;
}

int CourseCameraTable::collect(float position, CourseCamera **out, int capacity) {
    float current = wrap(position);
    float interval = period();
    int index = find(current);
    int written = 0;
    if (index >= 0) {
        while (entries[index].start <= current && written < capacity) {
            if (current < entries[index].end) {
                out[written++] = &entries[index];
            }
            if (++index >= count) {
                float previous = current;
                current -= interval;
                index -= count;
                if (!(current < previous)) {
                    return written;
                }
            }
        }
    }
    return written;
}

CameraRange *CourseCameraTable::rangeAt(float position) {
    if (position < 0.0f) {
        return 0;
    }
    if (position > lapLength) {
        position -= (int)(position / lapLength) * lapLength;
    }
    float next = position + lapLength;
    CameraRange *range = ranges;
    for (unsigned int i = 0; i < rangeCount; ++i, ++range) {
        if (range->start <= position || position <= range->end ||
            range->start <= next || next <= range->end) {
            return range;
        }
    }
    return 0;
}

int CameraRange::intersects(float from, float to, unsigned int mask) {
    if (start < from && end < from) {
        return 0;
    }
    if (to < start && to < end) {
        return 0;
    }
    return (flags & mask) != 0;
}

int CourseCameraTable::intersects(float from, float to, unsigned int mask) {
    if (from < 0.0f || to < from) {
        return 0;
    }
    CameraRange *range = ranges;
    for (unsigned int i = 0; i < rangeCount; ++i, ++range) {
        if (range->intersects(from, to, mask)) {
            return 1;
        }
    }
    if (to > lapLength) {
        float end = to - lapLength;
        range = ranges;
        for (unsigned int i = 0; i < rangeCount; ++i, ++range) {
            if (range->intersects(0.0f, end, mask)) {
                return 1;
            }
        }
    }
    return 0;
}
