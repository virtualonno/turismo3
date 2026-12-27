#include "core/garage/course_best.h"
#include "core/garage/course_catalog.h"
#include "core/garage/record_data.h"

CourseBest::CourseBest() {
    reset();
}

void CourseBest::reset() {
    time = 0x157529ff;
}

void CourseBest::record(unsigned candidate) {
    if (time == 0x157529ff || candidate < time) time = candidate;
}

unsigned int courseBestTime(unsigned int best) {
    return ((CourseBest *)best)->time;
}

int courseBestPackedSize(void) {
    return sizeof(CourseBest);
}

unsigned int loadCourseBest(unsigned int best, unsigned int source) {
    ((CourseBest *)best)->time = *(const unsigned int *)source;
    return source + sizeof(CourseBest);
}

unsigned int saveCourseBest(unsigned int best, unsigned int dest) {
    *(unsigned int *)dest = ((const CourseBest *)best)->time;
    return dest + sizeof(CourseBest);
}

CourseBests::CourseBests() {
    reset();
}

void CourseBests::reset() {
    for (int i = 0; i < 44; ++i) entries[i].reset();
}

CourseBest *CourseBests::lookup(const char *course) {
    CourseCatalog *catalog = (CourseCatalog *)getCourseDatabase();
    return &entries[catalog->bestIndex(course)];
}

void CourseBests::record(const char *course, unsigned time) {
    lookup(course)->record(time);
}

unsigned CourseBests::timeFor(const char *course) {
    return courseBestTime((unsigned)lookup(course));
}

int courseBestBytes() {
    return courseBestPackedSize() * 44;
}

unsigned readCourseBests(unsigned *times, unsigned source) {
    typedef unsigned (*ReadBest)(unsigned, unsigned, int);
    for (int i = 43; i >= 0; --i)
        source = ((ReadBest)loadCourseBest)((unsigned)times++, source, 0);
    return source;
}

unsigned writeCourseBests(const unsigned *times, unsigned dest) {
    for (int i = 43; i >= 0; --i, ++times)
        dest = saveCourseBest((unsigned)times, dest);
    return dest;
}
