#ifndef GT3_CORE_MENU_SELECTION_CURSOR_HOST_H
#define GT3_CORE_MENU_SELECTION_CURSOR_HOST_H

#include "core/menu/mini_cursor.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

// The page a miniature strip belongs to. It names the picture for each entry of the index.
struct SelectionCursorHost {
    virtual ~SelectionCursorHost();
};

typedef void (SelectionCursorHost::*MiniFormatter)(char *, int, int) const;

MiniCursor *createTrialMiniCursor(SelectionCursorHost *self, const char *name, SmartIndexT<int> &index,
                                  MiniFormatter formatName, int player);

} // namespace gt2k_menu

#endif
