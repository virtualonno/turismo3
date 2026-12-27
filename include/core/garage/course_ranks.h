#ifndef GT3_CORE_GARAGE_COURSE_RANKS_H
#define GT3_CORE_GARAGE_COURSE_RANKS_H

#include "core/garage/best_rank.h"

struct CourseRank : BestRank {
    CourseRank();
    void reset();
    int packedSize() const;
    unsigned read(unsigned source);
    unsigned write(unsigned destination) const;
};

struct CourseRanks {
    CourseRank entries[382];
    CourseRanks();
    int countFirst() const;
    bool allFirst() const;
    void reset();
    int courseCount() const;
    int packedSize() const;
    unsigned write(unsigned dest) const;
    CourseRank *lookup(int course);
    int improve(int course, int rank);
    int rankFor(int course);
    bool meetsRank(int rank);
    bool meetsFirst();
    bool meetsSecond();
    bool meetsThird();
    bool checkGroup(int group);
    bool checkGroupEight();
    bool checkGroupSeven();
};

#endif
