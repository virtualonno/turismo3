#ifndef CORE_GARAGE_COURSE_BEST_H
#define CORE_GARAGE_COURSE_BEST_H

/* The fastest lap driven on each course, in the catalogue's order. */
struct CourseBest {
    unsigned time;

    CourseBest();
    void reset();
    void record(unsigned);
};

struct CourseBests {
    CourseBest entries[44];

    CourseBests();
    CourseBest *lookup(const char *course);
    void record(const char *course, unsigned time);
    unsigned timeFor(const char *course);
    void reset();
};

#endif
