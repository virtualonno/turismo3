#include "core/menu/smart_index.h"

namespace gt2k_menu {

template <class T>
void SmartIndexT<T>::normalize() {
    if (m_min == m_max) {
        m_value = m_max;
    } else if (m_value < m_min) {
        m_value = m_min;
    } else if (m_value >= m_max) {
        m_value = m_max - 1;
    }
}

template <class T>
void SmartIndexT<T>::setRange(T minValue, T maxValue) {
    m_min = minValue;
    m_max = maxValue;
    normalize();
}

template <class T>
void SmartIndexT<T>::setValue(T value) {
    m_value = value;
    normalize();
}

template <class T>
T SmartIndexT<T>::getRange() const {
    return m_max - m_min;
}

template <class T>
T SmartIndexT<T>::getValue() const {
    return m_value;
}

template <class T>
int SmartIndexT<T>::isValid(T) const {
    return 1;
}

template <class T>
bool SmartIndexT<T>::move(T delta) {
    T prev = m_value;
    m_value += delta;
    if (m_clamp == WrapIndex) {
        if (m_value < m_min || m_value >= m_max) {
            m_wrapped = true;
        } else {
            m_wrapped = false;
        }
        while (m_value < m_min) {
            m_value += m_max - m_min;
        }
        while (m_value >= m_max) {
            m_value -= m_max - m_min;
        }
    } else {
        if (m_value < m_min) {
            m_value = m_min;
        }
        if (m_value >= m_max) {
            m_value = m_max - 1;
        }
    }
    return prev != m_value;
}

template void SmartIndexT<int>::normalize();
template void SmartIndexT<int>::setRange(int, int);
template void SmartIndexT<int>::setValue(int);
template int SmartIndexT<int>::getRange() const;
template int SmartIndexT<int>::getValue() const;
template int SmartIndexT<int>::isValid(int) const;
template bool SmartIndexT<int>::move(int);

} // namespace gt2k_menu
