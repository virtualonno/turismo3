#ifndef CORE_GARAGE_RECORD_DATA_H
#define CORE_GARAGE_RECORD_DATA_H

struct CourseDatabase;

extern "C" {
CourseDatabase *getCourseDatabase(void);
}

struct GroupedRecords;
int findCompactRecord(const GroupedRecords *records, const char *name, int key);

#endif
