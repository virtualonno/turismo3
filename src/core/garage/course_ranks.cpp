#include "core/garage/course_catalog.h"

#include "core/garage/course_ranks.h"

#include "core/garage/race_category.h"

#include "core/garage/record_data.h"

#include "core/garage/award_race.h"

#include "core/garage/trial_record.h"

#include <string.h>

CourseRank::CourseRank() {
    rank = 8;
}

void CourseRank::reset() {
    rank = 8;
}

int CourseRank::packedSize() const {
    return bestRankPackedSize();
}

unsigned CourseRank::read(unsigned source) {
    return loadBestRank((unsigned)this, source);
}

unsigned CourseRank::write(unsigned destination) const {
    return saveBestRank((unsigned)this, destination);
}

CourseRanks::CourseRanks() {
    reset();
}

void CourseRanks::reset() {
    for (int i = 0; i < 382; ++i)
        entries[i].reset();
}

int CourseRanks::countFirst() const {
    int n = courseCatalogCourseCount((unsigned)getCourseDatabase());
    int count = 0;
    for (int i = 0; i < n; ++i)
        if (entries[i].rank == 0) ++count;
    return count;
}

int CourseRanks::courseCount() const {
    return courseCatalogCourseCount((unsigned)getCourseDatabase());
}

CourseRank *CourseRanks::lookup(int course) {
    CourseCatalog *catalog = (CourseCatalog *)getCourseDatabase();
    return entries + catalog->courseIndex((const char *)course);
}

int CourseRanks::improve(int course, int rank) {
    return lookup(course)->improve(rank);
}

int CourseRanks::rankFor(int course) {
    return lookup(course)->rank;
}

bool CourseRanks::meetsRank(int rank) {
    int ok = 1;
    int n = courseCatalogCourseCount((unsigned)getCourseDatabase());
    for (int i = 0; i < n; ++i) {
        const char *code = courseCatalogCourseName((unsigned)getCourseDatabase(), i);
        int len = strlen(code);
        char name[64];
        if (code[len - 4] != '0' || code[len - 3] != '0') {
            if (code[len - 2] != '0' || code[len - 1] != '0') continue;
            strcpy(name, code);
            // A series code ends in 00; the first race supplies its rank.
            ++name[len - 1];
            AwardRace db;
            db.select(carDatabaseKey(name));
            if (awardRaceRecord(db)->rank == rank && lookup((int)code)->rank) {
                ok = 0;
                break;
            }
        } else {
            strcpy(name, code);
            AwardRace db;
            db.select(carDatabaseKey(name));
            if (awardRaceRecord(db)->rank == rank && lookup((int)code)->rank) {
                ok = 0;
                break;
            }
        }
    }
    return ok;
}

bool CourseRanks::meetsFirst() {
    return meetsRank(1);
}

bool CourseRanks::meetsSecond() {
    return meetsRank(2);
}

bool CourseRanks::meetsThird() {
    return meetsRank(3);
}

bool CourseRanks::checkGroup(int group) {
    int ok = 1;
    int n = courseCatalogCourseCount((unsigned)getCourseDatabase());
    for (int i = 0; i < n; ++i) {
        const char *code = courseCatalogCourseName((unsigned)getCourseDatabase(), i);
        RaceCategory type;
        int sub;
        parseRaceCode(code, &type, &sub);
        if (type == group && lookup((int)code)->rank != 0) {
            ok = 0;
            break;
        }
    }
    return ok;
}

bool CourseRanks::checkGroupEight() {
    return checkGroup(8);
}

bool CourseRanks::checkGroupSeven() {
    return checkGroup(7);
}

bool CourseRanks::allFirst() const {
    int first = countFirst();
    return first == courseCount();
}

int CourseRanks::packedSize() const {
    return entries[0].packedSize() * 382;
}

unsigned readCourseRanks(CourseRank *rank, unsigned source) {
    typedef unsigned (CourseRank::*ReadRank)(unsigned, int);
    for (int i = 381; i >= 0; --i)
        source = (rank++->*(ReadRank)&CourseRank::read)(source, 0);
    return source;
}

unsigned CourseRanks::write(unsigned dest) const {
    const CourseRank *entry = entries;
    for (int i = 381; i >= 0; --i, ++entry)
        dest = entry->write(dest);
    return dest;
}
