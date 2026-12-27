#ifndef GT3_CORE_REWARDS_TROPHY_SELECTION_H
#define GT3_CORE_REWARDS_TROPHY_SELECTION_H

#include "core/garage/garage_random.h"
#include "core/system/pdistd_random.h"
#include "gt3/edition.h"

// A trophy by its table and its place there: 0 the license trophies, 1 the championship ones.
struct TrophySelection {
    char kind;
    int index;

    TrophySelection() : kind(-1), index(0) {}
    int isKind(int value) const { return kind == value; }
    void selectFixed(int trophy);
    void selectRandom(int trophy);
    void formatPath(char *path) const;
};

static inline float awardRandomFloat() {
#if GT3_GARAGE_RANDOM_STREAM
    return garageRandomAt(1);
#else
    return pdistd::randFloat();
#endif
}

#endif
