#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/raw_factory.h"

namespace gt2k_menu {

RawCheckBox::RawCheckBox(const RawWindowParam *param) : RawListItem(param) {
    const char *offImg = (const char *)param->words[5];
    const char *onImg = (const char *)param->words[4];
    const char *onFocusImg = (const char *)param->words[6];
    const char *offFocusImg = (const char *)param->words[7];

    m_icons[0][0] = offImg ? offImg : "check_off";
    m_icons[1][0] = onImg ? onImg : "check_on";
    m_icons[0][1] = offFocusImg ? offFocusImg : "check_off_focus";
    m_icons[1][1] = onFocusImg ? onFocusImg : "check_on_focus";
    m_focus = 0;
    m_checked = 0;
    updateImage();
}

RawCheckBox::~RawCheckBox() {}

int RawCheckBox::onKeyEvent(RawEvent *event) {
    if (isHierarchyVisible() == 0) {
        return 1;
    }
    if (event->active != 0) {
        postNotify(7, 0);
        return 0;
    }
    return 1;
}

int RawCheckBox::onNotify(RawWindow *sender, int message, int arg) {
    if (this == sender && message == 7) {
        toggle();
    }
    return RawWindow::onNotify(sender, message, arg);
}

void RawCheckBox::onRawStateChange(int focus) {
    m_focus = focus;
    updateImage();
}

void RawCheckBox::setChecked(int checked) {
    m_checked = checked;
    updateImage();
}

void RawCheckBox::toggle() {
    setChecked(m_checked ^ 1);
}

void RawCheckBox::updateImage() {
    setImage(m_icons[m_checked][m_focus], 0, 0);
}

int RawCheckBox::isChecked() const {
    return m_checked;
}

} // namespace gt2k_menu
