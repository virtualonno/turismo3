#ifndef GT3_CORE_MENU_NAMED_ENTRY_H
#define GT3_CORE_MENU_NAMED_ENTRY_H

namespace gt2k_menu {

// Page scripts look up callbacks, widgets and resources by name.
template<class T>
struct NamedEntry {
    const char *name;
    T value;

    NamedEntry(const char *entryName, T entryValue) : name(entryName), value(entryValue) {}
};

template<class T>
struct NamedTable {
    const char *name;
    T *entries;
    int count;

    NamedTable(const char *tableName, T *tableEntries, int entryCount)
        : name(tableName), entries(tableEntries), count(entryCount) {}
};

typedef int (*EndingTest)();
typedef const char *(*EndingMessage)();

} // namespace gt2k_menu

#endif
