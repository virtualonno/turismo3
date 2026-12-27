#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/raw_factory.h"

namespace gt2k_menu {

RawScrollRange::RawScrollRange() {
    page = 100.0f;
    step = 10.0f;
    minVal = 0.0f;
    maxVal = 0.0f;
    pos = 0.0f;
}

RawScrollBar::RawScrollBar(const RawWindowParam *param) : RawWindow(param) {
    m_scrollField0 = 0;
    m_scrollField1 = 0;
    m_scrollField2 = 0;
}

RawScrollBar::~RawScrollBar() {}

} // namespace gt2k_menu
