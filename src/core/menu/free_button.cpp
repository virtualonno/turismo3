#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/free_button.h"

extern "C" int menuControlSelectUpOrLeft__FUiUl(void *pad, int horizontal);
extern "C" int menuControlSelectDownOrRight__FUiUl(void *pad, int horizontal);

namespace gt2k_menu {

/* What the last selected free button's list looked like, for the button the selection moves to. */
float g_freeButtonScrollOffset = 0.0f;
int g_freeButtonItemCount = 0;
int g_freeButtonTriggered = 0;

FreeButton::FreeButton(ButtonList *owner, int horizontal, int wrap, float offset, PageResources *resources,
                       const ButtonEntry *entry, const void *layout, int names,
                       int count, int listHorizontal, int listWrap,
                       bool scrollable, int index)
    : Button(owner, horizontal, offset, resources, entry, static_cast<const char *>(layout), scrollable, index) {
    m_list = new ButtonList(listHorizontal, listWrap, reinterpret_cast<int>(resources), m_posX.getPosition(),
                            m_posY.getPosition(), m_scaleX, m_scaleY,
                            reinterpret_cast<const char **>(names), count, 4.0f, scrollable, 0, 0);
    m_list->attachTo(this);
    if (!index)
        onSelect();
    else
        onDeselect();
    g_freeButtonScrollOffset = 0.0f;
    g_freeButtonItemCount = 0;
    g_freeButtonTriggered = 0;
}

FreeButton::~FreeButton() {}

void FreeButton::setVisible(int visible) {
    Button::setVisible(visible);
    if (m_list) {
        m_list->setItemsHidden(visible ^ 1);
    }
}

void FreeButton::bind(void *owner, void *arg) {
    m_list->bind(owner, arg);
}

void FreeButton::onUpdate() {
    Button::onUpdate();
    m_list->m_posX.setPosition(m_drawX);
    m_list->m_posY.setPosition(m_drawY);
    if (!m_list->hidesSelection()) {
        g_freeButtonScrollOffset = m_list->centerScrollOffset();
        g_freeButtonItemCount = m_list->size();
    }
}

int FreeButton::onPad(void *pad) {
    m_list->updateEntry(pad);
    if (menuControlSelectUpOrLeft__FUiUl(pad, m_list->isHorizontal()) || menuControlSelectDownOrRight__FUiUl(pad, m_list->isHorizontal())) {
        g_freeButtonTriggered = 1;
    }
    return 1;
}

void FreeButton::decide() {
    m_list->decide();
}

void FreeButton::onSelect() {
    if (g_freeButtonTriggered || g_freeButtonItemCount >= m_list->size()) {
        m_list->selectAtOffset(g_freeButtonScrollOffset);
    }
    m_list->showSelection();
    g_freeButtonTriggered = 0;
}

void FreeButton::onDeselect() {
    m_list->hideSelection();
}

} // namespace gt2k_menu
