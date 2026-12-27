#include "core/graphics/model_grid_search.h"
#include "ee_hw.h"
#include "gt3/compiler.h"
#include <float.h>

void ModelGridSearch::fixup() {
    int delta = (char *)this - (char *)origin;
    origin = this;
    cells = (ModelGridPoint ***)(delta + (unsigned)cells);
    for (int i = 0; i < width * height; ++i) {
        if (cells[i]) {
            cells[i] = (ModelGridPoint **)(delta + (unsigned)cells[i]);
            for (ModelGridPoint **item = cells[i]; *item; ++item)
                *item = (ModelGridPoint *)(delta + (unsigned)*item);
        }
    }
    base = (ModelGridPoint *)(delta + (unsigned)base);
    ModelGridPoint *point = base;
    for (int left = count; left > 0; --left, ++point)
        point->data = (char *)(delta + (unsigned)point->data);
}

#define PREFETCH(field) EE_PREF_LOAD(field)

/* Returns the candidate when take is nonzero, else the current point. Volatile, so the
   next list entry is read only after the choice is made. */
static inline ModelGridPoint *selectPoint(ModelGridPoint *current, ModelGridPoint *candidate, int take) {
    __asm__ volatile("movn %0, %1, %2" : "+r"(current) : "r"(candidate), "r"(take));
    return current;
}

unsigned char *ModelGridSearch::find(float x, float y, float z) {
    int column = (x - minX) * width * inverseWidth;
    int row = (z - minZ) * height * inverseHeight;
    if (column < 0) column = 0;
    else if (column > width - 1) column = width - 1;
    if (row < 0) row = 0;
    else if (row > height - 1) row = height - 1;

    ModelGridPoint **list = cells[row * width + column];
    float nearest = FLT_MAX;
    ModelGridPoint *best = *list;
    while (*list) {
        ModelGridPoint *point = *list;
        float dx = point->x - x;
        float dy = point->y - y;
        float dz = point->z - z;
        ModelGridPoint *next = list[1];
        PREFETCH(next->x);
        EE_MULA_S_SELF(dx);
        ++list;
        EE_MADDA_S_SELF(dy);
        PREFETCH(next->z);
        float distance;
        EE_MADD_S_SELF(distance, dz);
        union { float value; int bits; } difference;
        difference.value = nearest - distance;
        EE_MIN_S(nearest, nearest, distance);
        best = selectPoint(best, point, difference.bits > 0);
    }
    return reinterpret_cast<unsigned char *>(best);
}

ee_u64 modelTrackEntryAt(unsigned int param_0, unsigned int param_1) {
    return (int)(*(unsigned int *)(unsigned char *)(param_0 + 52) + (param_1 << 4));
}

unsigned ModelGridSearch::index(float x, float y, float z) {
    return (unsigned)(find(x, y, z) - (unsigned char *)base) >> 4;
}
