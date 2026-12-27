#ifndef GT3_CORE_MENU_STRING_RING_H
#define GT3_CORE_MENU_STRING_RING_H

#include "core/menu/smart_index.h"

namespace gt2k_menu {

#if !defined(GT3_CORE_MENU_SMART_INDEX_DOUBLE_RANGE_H) && !defined(GT3_EMIT_SMART_INDEX_VTABLE)
extern template class SmartIndexT<int>;
#endif

// The names of the pages last visited. A full ring drops the oldest one.
class StringRing {
    char m_entries[32][64];
    SmartIndexT<int> m_head;
    SmartIndexT<int> m_tail;

public:
    StringRing();
    void push(const char *str);
    void pop();
    const char *last() const;
    const char *first() const;
};

} // namespace gt2k_menu

#endif
