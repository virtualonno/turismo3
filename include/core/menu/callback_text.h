#ifndef GT3_CORE_MENU_CALLBACK_TEXT_H
#define GT3_CORE_MENU_CALLBACK_TEXT_H

#include "core/menu/object.h"

namespace gt2k_menu {

/* A text that a function writes: once when it is made, or anew for every frame. */
class CallbackText : public Item {
    void (*m_format)(void *, char *, int);
    void *m_context;
    char m_text[128];
    int m_cached;

public:
    CallbackText(void (*format)(void *, char *, int), void *context, int data, int arg, int isCached);
    virtual void onDraw();
};

} // namespace gt2k_menu

#endif
