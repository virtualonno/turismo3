#ifndef GT3_CORE_MENU_SMART_INDEX_DOUBLE_RANGE_H
#define GT3_CORE_MENU_SMART_INDEX_DOUBLE_RANGE_H

#if defined(__GNUG__) && defined(SMART_INDEX_DOUBLE_RANGE_OWNER)
#pragma interface
#endif

#ifdef SMART_INDEX_DOUBLE_RANGE_OWNER
extern "C" {
extern int smartIndexIntType[2] __asm__("__tiQ29gt2k_menut11SmartIndexT1Zi");
void __rtti_user(void *type, const char *name);
}

inline void *resultIndexType() {
    if (!smartIndexIntType[0])
        __rtti_user(smartIndexIntType, "Q29gt2k_menut11SmartIndexT1Zi");
    return smartIndexIntType;
}
#endif

#include "core/menu/smart_index.h"

namespace gt2k_menu {

class SmartIndexDoubleRange : public SmartIndexT<int> {
    int lower;
    int upper;

public:
    SmartIndexDoubleRange();
    void setRange(int first, int end);
    void setActiveRange(int first, int end);
    void setValue(int value);
    virtual bool move(int delta);
};

} // namespace gt2k_menu

#endif
