#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/callback_text.h"

extern void *findPageItemResourceTexture(unsigned int a, unsigned int b);

namespace gt2k_menu {

CallbackText::CallbackText(void (*format)(void *, char *, int), void *context, int data, int arg, int isCached)
    : Item(data, arg), m_format(format), m_context(context), m_cached(isCached) {
    if (m_cached) {
        m_format(m_context, m_text, 128);
    }
}

void CallbackText::onDraw() {
    if (!m_cached) {
        m_format(m_context, m_text, 128);
    }
    setText(m_text);
    Item::onDraw();
}

CallbackText *createCallbackText(void *owner, unsigned int a, int unused, unsigned int b, void (*callback)(void *, char *, int), int flag) {
    void *data = findPageItemResourceTexture(a, b);
    int isOne = (flag == 1);
    CallbackText *text = new CallbackText(callback, owner, static_cast<int>(b), reinterpret_cast<int>(data), isOne);
    return text;
}

} // namespace gt2k_menu
