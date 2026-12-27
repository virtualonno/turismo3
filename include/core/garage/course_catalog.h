#ifndef CORE_GARAGE_COURSE_CATALOG_H
#define CORE_GARAGE_COURSE_CATALOG_H

/* The product file stores every pointer as an offset from the row that holds it. fixup() turns
   the offsets of one row, or of a table and all its rows, into addresses. */

struct CourseRow {
    const char *name;
    int value;

    CourseRow *fixup();
};

struct CourseBestRow {
    const char *name;

    CourseBestRow *fixup();
};

// A car that an event awards, drawn by its odds where the event offers several.
struct CourseEvent {
    int number;
    const char *carCode;
    unsigned color;
    int odds;

    CourseEvent *fixup();
};

struct EventGroup {
    const char *name;
    int count;
    CourseEvent **events;

    EventGroup *fixup();
};

struct PriceRow {
    const char *name;
    int price;

    PriceRow *fixup();
};

// When the title page starts a demo, and the option its races run with.
struct DemoSettings {
    int idleSeconds;
    int option;
};

// A race that the title page shows by itself, and a replay the memory card page offers. Those that
// require it only show once every test of the S license is passed.
struct DemoRow {
    const char *event, *course;
    const char *car;
    int position;
    int required;

    DemoRow *fixup();
};

struct DemoReplayRow {
    const char *name;
    int required;

    DemoReplayRow *fixup();
};

template<class T> struct CatalogTable {
    int count;
    T **rows;

    CatalogTable *fixup();
};

struct CatalogDirectory;
struct WideDirectory;
struct CompactDirectory;

/* The product configuration, gameconf/product.gcf. GroupedRecords reads its two directories. */
struct CourseCatalog {
    void *file;
    CatalogDirectory *directory;
    DemoSettings *demoSettings;
    WideDirectory *wide;
    CompactDirectory *compact;
    CatalogTable<DemoRow> *demos;
    CatalogTable<CourseRow> *courses;
    CatalogTable<CourseBestRow> *bests;
    CatalogTable<EventGroup> *groups;
    CatalogTable<PriceRow> *prices;
    CatalogTable<DemoReplayRow> *demoReplays;

    CourseCatalog(const char *path);
    CourseRow **course(const char *key) const;
    int contains(const char *key) const;
    unsigned courseIndex(const char *key) const;
    int courseValue(const char *key) const;
    CourseBestRow **best(const char *key) const;
    unsigned bestIndex(const char *key) const;
    EventGroup *group(const char *key) const;
    int eventCount(const char *key) const;
    unsigned groupIndex(const char *key) const;
    int eventValue(const char *key, int index) const;
    PriceRow *price(const char *key) const;
};

int courseCatalogCourseCount(unsigned catalog);
const char *courseCatalogCourseName(unsigned catalog, unsigned index);

#endif
