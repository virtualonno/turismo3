#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/concurrent_button.h"

namespace gt2k_menu {

ConcurrentButton::ConcurrentButton(ButtonList *owner, int horizontal, int wrap, float offset, PageResources *resources,
                                   const ButtonEntry *entry, const void *layout, int names,
                                   int count, int listHorizontal, int listWrap,
                                   bool scrollable, int index)
    : Button(owner, horizontal, offset, resources, entry, static_cast<const char *>(layout), scrollable, index) {
    m_list = new ButtonList(listHorizontal, listWrap, reinterpret_cast<int>(resources), m_posX.getPosition(),
                            m_posY.getPosition(), m_scaleX, m_scaleY,
                            reinterpret_cast<const char **>(names), count, 4.0f, scrollable, 0, 0);
    m_list->attachTo(this);
    m_activeState = FlagOn;
}

ConcurrentButton::~ConcurrentButton() {}

void ConcurrentButton::setVisible(int visible) {
    Button::setVisible(visible);
    if (m_list) {
        m_list->setItemsHidden(visible ^ 1);
    }
}

void ConcurrentButton::bind(void *owner, void *arg) {
    m_list->bind(owner, arg);
}

void ConcurrentButton::onUpdate() {
    Button::onUpdate();
    m_list->m_posX.setPosition(m_drawX);
    m_list->m_posY.setPosition(m_drawY);
}

int ConcurrentButton::onPad(void *pad) {
    m_list->updateEntry(pad);
    return 1;
}

void ConcurrentButton::decide() {
    m_list->decide();
}

} // namespace gt2k_menu
