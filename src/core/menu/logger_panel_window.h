#ifndef GT3_LOGGER_PANEL_WINDOW_H
#define GT3_LOGGER_PANEL_WINDOW_H

namespace gt2k_menu {

extern "C" void __tfQ29gt2k_menu6Object(void);
extern "C" void __tfQ29gt2k_menu9RawWindow(void);
extern "C" void *__dynamic_cast(void (*)(void), void (*)(void), int, void *, void (*)(void), void *);

struct WindowType {
    short adjustment;
    void (*type)(void);
};

// A window reached only through its dispatch table, whose first entry is its type.
struct PanelWindow {
    char data[28];
    WindowType *dispatch;
    void *cast(void (*target)(void)) {
        return __dynamic_cast(dispatch->type, target, 1, (char *)this + dispatch->adjustment, __tfQ29gt2k_menu6Object, this);
    }
};

struct PanelOwner {
    char data[16];
    PanelWindow *parent;
};

} // namespace gt2k_menu

#endif
