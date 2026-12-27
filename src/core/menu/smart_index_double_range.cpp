#include "core/menu/smart_index_double_range.h"

namespace gt2k_menu {

SmartIndexDoubleRange::SmartIndexDoubleRange() : lower(0), upper(1) {}

void SmartIndexDoubleRange::setRange(int first, int end) {
    SmartIndexT<int>::setRange(first, end);
    lower = first;
    upper = end;
}

static inline void normalizeActive(int &value, int lower, int upper) {
    if (lower == upper)
        value = upper;
    else if (value < lower)
        value = lower;
    else if (value >= upper)
        value = upper - 1;
}

void SmartIndexDoubleRange::setActiveRange(int first, int end) {
    if (first != end) {
        lower = first;
        upper = end;
        normalizeActive(m_value, lower, upper);
    }
}

void SmartIndexDoubleRange::setValue(int value) {
    m_value = value;
    normalizeActive(m_value, lower, upper);
}

bool SmartIndexDoubleRange::move(int delta) {
    int prev = m_value;
    m_value += delta;
    if (m_clamp == WrapIndex) {
        if (m_value < lower || m_value >= upper) {
            m_wrapped = true;
        } else {
            m_wrapped = false;
        }
        while (m_value < lower) {
            m_value += upper - lower;
        }
        while (m_value >= upper) {
            m_value -= upper - lower;
        }
    } else {
        if (m_value < lower) {
            m_value = lower;
        }
        if (m_value >= upper) {
            m_value = upper - 1;
        }
    }
    return prev != m_value;
}

} // namespace gt2k_menu
