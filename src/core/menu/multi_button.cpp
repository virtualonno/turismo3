#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/multi_button.h"
#include "core/menu/button_list_input.h"
#include "core/menu/page_resources.h"

namespace gt2k_menu {

MultiButton::MultiButton(ButtonList *owner, int horizontal, int wrap, float offset, PageResources *resources,
                         const ButtonEntry *entry, const void *layout, int names,
                         int count, int listHorizontal, int listWrap,
                         int scrollable, int index, int param, const MultiButtonSpec &spec)
    : Button(owner, horizontal, offset, resources, entry, static_cast<const char *>(layout), scrollable, index),
      m_action(spec.action), m_selection(spec.selection), m_param(param) {
    const char **items = reinterpret_cast<const char **>(names);
    int outside = 0;
    ButtonListLayout *first = static_cast<ButtonListLayout *>(resources->findItem(items[0]));
    float x = first->x + first->w * 0.5f;
    float y = 448.0f - (first->y + first->h * 0.5f);
    if (x + first->w * 0.5f < 0.0f || x - first->w * 0.5f > 640.0f ||
        y + first->h * 0.5f < 0.0f || y - first->h * 0.5f > 448.0f)
        outside = 1;
    m_list = new ButtonList(listHorizontal, listWrap, reinterpret_cast<int>(resources), m_posX.getPosition(),
                            m_posY.getPosition(), m_scaleX, m_scaleY, items, count,
                            4.0f, outside, m_selection, 0);
    m_list->resetScroll();
    m_list->attachTo(this);
}

MultiButton::~MultiButton() {}

void MultiButton::setVisible(int visible) {
    Button::setVisible(visible);
    if (m_list) {
        m_list->setItemsHidden(visible ^ 1);
    }
}

void MultiButton::bind(void *owner, void *arg) {
    m_list->bind(owner, arg);
}

void MultiButton::onUpdate() {
    Button::onUpdate();
    m_list->m_posX.setPosition(m_drawX);
    m_list->m_posY.setPosition(m_drawY);
}

int MultiButton::onPad(void *pad) {
    m_action(m_param, m_list->currentIndex());
    m_list->updateEntry(pad);
    return !static_cast<ButtonListInput *>(pad)->decide;
}

void MultiButton::decide() {
    m_list->decide();
}

} // namespace gt2k_menu
