#ifndef GT3_CORE_MENU_BUTTON_LIST_INDEX_DEFERRED_H
#define GT3_CORE_MENU_BUTTON_LIST_INDEX_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

extern "C" {
void __rtti_user(void *, const char *);
extern int smartIndexIntType[2] __asm__("__tiQ29gt2k_menut11SmartIndexT1Zi");

inline void *buttonListIndexType() {
    if (!smartIndexIntType[0])
        __rtti_user(smartIndexIntType, buttonListIndexNameLocal);
    return smartIndexIntType;
}
}

#endif
