#ifndef GT3_CORE_MENU_CONTROL_INIT_DISPATCH_H
#define GT3_CORE_MENU_CONTROL_INIT_DISPATCH_H

namespace gt2k_menu {

// A page control seen through its table alone, which follows 648 bytes of state.
struct ControlInitDispatch {
    unsigned char controlHeader[0x288];
    virtual void pad0();
    virtual void initSub();
};

} // namespace gt2k_menu

#endif
