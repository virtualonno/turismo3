#ifndef GT3_CORE_GARAGE_GROUPED_RECORDS_H
#define GT3_CORE_GARAGE_GROUPED_RECORDS_H

struct WideRecord {
    int key, value;
    short enabled, groupLevel;
    int detailValue;

    WideRecord *fixup();
};

struct WideGroup {
    int key, count;
    WideRecord **entries;

    WideGroup *fixup();
};

struct CompactRecord {
    int key;
    signed char enabled, subCategory;
    short groupIndex;
    int entryValue;

    CompactRecord *fixup();
};

struct CompactGroup {
    int key, count;
    CompactRecord **entries;

    CompactGroup *fixup();
};

struct WideDirectory {
    int count;
    WideGroup **groups;

    WideDirectory *fixup();
    WideGroup *find(int key) const;
    WideRecord *entry(int index, int key) const;
};

struct CompactDirectory {
    int count;
    CompactGroup **groups;

    CompactDirectory *fixup();
    CompactGroup *find(int key) const;
    CompactRecord *entry(int index, int key) const;
};

struct GroupedRecords {
    int reserved[3];
    WideDirectory *wide;
    CompactDirectory *compact;

    int wideEnabled(int index, int key) const;
    int compactEnabled(int index, int key) const;
    int wideCount(int key) const;
    int wideKey(int index, int key) const;
    int wideValue(int index, int key) const;
    int wideField10(int index, int key) const;
    int wideField12(int index, int key) const;
    int compactCount(int key) const;
    int compactKey(int index, int key) const;
    int compactField5(int index, int key) const;
    int compactField6(int index, int key) const;
    int compactField8(int index, int key) const;
};

#endif
