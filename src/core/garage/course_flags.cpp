#include "gt3/edition.h"
#include "core/garage/course_catalog.h"
#include "core/garage/course_flags.h"
#include "core/garage/record_data.h"
#include <string.h>

extern "C" void *gameStatusPlayerPtr(void *player) { return player; }

void clearEntries(unsigned char *p) {
    p += 199;
    for (int i = 199; i >= 0; --i)
        *p-- = 0;
}

void CourseFlags::mark(const char *group) {
    CourseCatalog *catalog = (CourseCatalog *)getCourseDatabase();
    flags[catalog->groupIndex(group)] = 1;
}

int CourseFlags::marked(const char *group) const {
    CourseCatalog *catalog = (CourseCatalog *)getCourseDatabase();
    return flags[catalog->groupIndex(group)] != 0;
}

int countSingleEventGroups(const CourseCatalog *catalog);
const char *eventCarCode(const CourseCatalog *catalog, const char *key, int index);
const char *eventCarCode(const CourseCatalog *catalog, const char *key, int index, int *changed);

// Japan uses the three-argument eventCarCode without the regional car-name replacement flag.
const char *lookupEventCar(const void *, const char *key, int index) {
#if !GT3_LOCALIZED_TEXT
    return eventCarCode((CourseCatalog *)getCourseDatabase(), key, index);
#else
    return eventCarCode((CourseCatalog *)getCourseDatabase(), key, index, 0);
#endif
}

float singleEventCompletion(const signed char *flags) {
    int completed = 0;
    for (int i = 0; i < 197; ++i)
        if (flags[i]) ++completed;
    return (float)completed / countSingleEventGroups((CourseCatalog *)getCourseDatabase());
}

int courseFlagsPackedSize(void) {
    return sizeof(CourseFlags);
}

const void *CourseFlags::load(const void *src) {
    memcpy(this, src, sizeof(*this));
    return (const char *)src + sizeof(*this);
}

void *CourseFlags::save(void *dst) const {
    memcpy(dst, this, sizeof(*this));
    return (char *)dst + sizeof(*this);
}
