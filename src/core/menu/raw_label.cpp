#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/raw_factory.h"

namespace gt2k_menu {

RawLabel::RawLabel(const RawWindowParam *param) : RawListItem(param) {
    const char *img = (const char *)param->words[4];
    setFocusImage(img ? img : "label_focus");
}

RawLabel::~RawLabel() {}

} // namespace gt2k_menu
