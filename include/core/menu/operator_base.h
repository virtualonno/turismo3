#ifndef GT3_CORE_MENU_OPERATOR_BASE_H
#define GT3_CORE_MENU_OPERATOR_BASE_H

namespace gt2k_menu {

class Operator {
public:
#ifdef GT3_EMIT_OPERATOR_DIRECT
    unsigned char m_state[36];
    virtual ~Operator() {}
#else
    unsigned char m_state[40];
#endif
};

} // namespace gt2k_menu

#endif
