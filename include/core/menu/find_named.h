#ifndef GT3_CORE_MENU_FIND_NAMED_H
#define GT3_CORE_MENU_FIND_NAMED_H

namespace gt2k_menu {

/* Resource tables hold pointers to named blocks; page tables hold the named
   records themselves. */
template<class T>
inline const char *nameOf(T *const *entry) { return (*entry)->name; }

template<class T>
inline const char *nameOf(const T *entry) { return entry->name; }

/* Binary search over a table sorted by name. */
template<class T>
T *findNamed(T *entries, int count, const char *name) {
    if (count <= 0)
        return 0;
    T *middle = entries + count / 2;
    const char *candidate = nameOf(middle);
    int i = 0;
    do {
        if (name[i] != candidate[i]) {
            if (name[i] < candidate[i]) {
                int before = count / 2;
                if (before <= 0)
                    return 0;
                return findNamed(entries, before, name);
            } else {
                int after = count - count / 2 - 1;
                if (after <= 0)
                    return 0;
                return findNamed(middle + 1, after, name);
            }
        }
    } while (name[i++]);
    return middle;
}

} // namespace gt2k_menu

#endif
