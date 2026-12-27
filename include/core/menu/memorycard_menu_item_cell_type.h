#ifndef GT3_CORE_MENU_MEMORYCARD_MENU_ITEM_CELL_TYPE_H
#define GT3_CORE_MENU_MEMORYCARD_MENU_ITEM_CELL_TYPE_H

#include "core/menu/plist.h"

namespace gt2k_menu {

class MemorycardMenuItem;

extern Cell<MemorycardMenuItem> memorycardMenuItemCellTypeDecl;

#ifndef GT3_CORE_MENU_MEMORYCARD_LAYER_H
class MemorycardMenuItem : public pCell {
public:
    virtual ~MemorycardMenuItem() {}
};
#endif

} // namespace gt2k_menu

#endif
