#ifndef GT3_CORE_MENU_SMART_INDEX_H
#define GT3_CORE_MENU_SMART_INDEX_H

#if defined(__GNUG__) && !defined(GT3_EMIT_SMART_INDEX_VTABLE)
#pragma interface
#endif

namespace gt2k_menu {

// What an index does when it moves past either end of its range.
enum IndexEdge { WrapIndex, ClampIndex };

template <class T>
class SmartIndexT {
public:
    T m_value;
    T m_min;
    T m_max;
    IndexEdge m_clamp;
    bool m_wrapped;

    SmartIndexT() : m_value(0), m_min(0), m_max(1), m_clamp(WrapIndex), m_wrapped(false) {}
    void normalize();
    void setRange(T minValue, T maxValue);
    void setValue(T value);
    void setClamp(IndexEdge edge) { m_clamp = edge; }
    T rawValue() const { return m_value; }
    T getMin() const { return m_min; }
    T getMax() const { return m_max; }
    IndexEdge getClamp() const { return m_clamp; }
    bool isWrapped() const { return m_wrapped; }

    virtual T getValue() const;
    virtual T getRange() const;
    virtual int isValid(T index) const;
    virtual bool move(T delta);
};

} // namespace gt2k_menu

#endif
