#ifndef GT3_CORE_MENU_GTMODE_EVENT_CONDITIONS_DEFERRED_H
#define GT3_CORE_MENU_GTMODE_EVENT_CONDITIONS_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

extern "C" {
void __rtti_user(void *, const char *);
extern int smartIndexIntType[2] __asm__("__tiQ29gt2k_menut11SmartIndexT1Zi");
extern const char gtModeIndexName[];
}

struct GtmodeControlDeferred {
    static void *indexType() __asm__("gtModeIndexType");
};

inline void *GtmodeControlDeferred::indexType() {
    if (!smartIndexIntType[0])
        __rtti_user(smartIndexIntType, gtModeIndexName);
    return smartIndexIntType;
}

#endif
