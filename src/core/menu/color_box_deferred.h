#ifndef GT3_CORE_MENU_COLOR_BOX_DEFERRED_H
#define GT3_CORE_MENU_COLOR_BOX_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

extern "C" {
void __rtti_user(void *, const char *);
extern int colorBoxSmartIndexType[2] __asm__("__tiQ29gt2k_menut11SmartIndexT1Zi");
extern const char colorBoxIndexName[];
}

struct ColorBoxDeferred {
    static void *indexType() __asm__("colorBoxIndexType");
};

inline void *ColorBoxDeferred::indexType() {
    if (!colorBoxSmartIndexType[0])
        __rtti_user(colorBoxSmartIndexType, colorBoxIndexName);
    return colorBoxSmartIndexType;
}

#endif
