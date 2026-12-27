#define GT3_EMIT_SMART_INDEX_VTABLE
#include "core/menu/string_ring.h"
#include "core/system/audio_rpc.h"

namespace gt2k_menu {

StringRing::StringRing() {
    m_head.setRange(0, 32);
    m_head.setValue(0);
    m_head.setClamp(WrapIndex);
    m_tail.setRange(0, 32);
    m_tail.setValue(0);
    m_tail.setClamp(WrapIndex);
}

void StringRing::push(const char *str) {
    SmartIndexT<int> &tail = m_tail;
    strcpy(m_entries[tail.rawValue()], str);
    tail.move(1);
    if (tail.rawValue() == m_head.rawValue()) {
        SmartIndexT<int> &head = m_head;
        head.move(1);
    }
}

void StringRing::pop() {
    SmartIndexT<int> &tail = m_tail;
    if (tail.rawValue() != m_head.rawValue()) {
        tail.move(-1);
    }
}

const char *StringRing::last() const {
    if (m_tail.rawValue() != m_head.rawValue()) {
        SmartIndexT<int> idx = m_tail;
        SmartIndexT<int> &ref = idx;
        ref.move(-1);
        return m_entries[idx.rawValue()];
    }
    return 0;
}

const char *StringRing::first() const {
    if (m_tail.rawValue() != m_head.rawValue())
        return m_entries[m_head.rawValue()];
    return 0;
}

} // namespace gt2k_menu
