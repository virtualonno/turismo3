#ifndef GT3_CORE_MENU_OPERATOR_LIST_H
#define GT3_CORE_MENU_OPERATOR_LIST_H

#include "core/menu/operator_base.h"
#include "core/menu/plist.h"

namespace gt2k_menu {

class OperatorHolder : public Operator, public Cell<OperatorHolder> {
public:
    virtual ~OperatorHolder() {}
};

class OperatorList : public List<OperatorHolder> {
public:
    virtual ~OperatorList() {}
};

} // namespace gt2k_menu

#endif
