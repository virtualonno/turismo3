#ifndef GT3_CORE_MENU_RECORDS_BUTTONS_DEFERRED_H
#define GT3_CORE_MENU_RECORDS_BUTTONS_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

struct ResultPanelIndex {
    unsigned char base[356];
    int index;
};

inline unsigned long resultPanelIndex(unsigned int panel) {
    return ((ResultPanelIndex *)panel)->index;
}

#endif
