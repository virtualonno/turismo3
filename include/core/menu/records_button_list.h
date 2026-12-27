#ifndef GT3_CORE_MENU_RECORDS_BUTTON_LIST_H
#define GT3_CORE_MENU_RECORDS_BUTTON_LIST_H

#include "core/menu/page_control.h"
#include "core/menu/records_menu_arg_type.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

/* The page of records a list is on, and the records it shows. */
struct RecordsListOwner : RecordsPage {
    RecordsListOwner(RecordsMenuArg *arg);
};

struct RecordsListRender : RecordsMenuArg {};

} // namespace gt2k_menu

#endif
