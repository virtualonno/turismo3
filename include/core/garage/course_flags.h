#ifndef CORE_GARAGE_COURSE_FLAGS_H
#define CORE_GARAGE_COURSE_FLAGS_H

struct CourseFlags {
    signed char flags[200];
    void mark(const char *group);
    int marked(const char *group) const;

    const void *load(const void *src);
    void *save(void *dst) const;
};


#endif
