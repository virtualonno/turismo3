#ifndef GT3_CORE_MENU_GARAGE_PANEL_ENTRIES_H
#define GT3_CORE_MENU_GARAGE_PANEL_ENTRIES_H

namespace gt2k_menu {

struct ButtonEntry;

struct PanelText {
    unsigned int flags;
    int style;
    const char *label;
    const char *font;
};

struct PanelLayout {
    char name[64];
    unsigned flags;
    float x, y;
    int depth;
    float width, height;
    int layoutFlags;
    PanelLayout *alternate;
    const void *texture;
    const void *colors;
    PanelText *text;
};

struct GaragePanelEntries {
    ButtonEntry **m_entries;
    ButtonEntry *m_storage;
    PanelLayout *m_layouts;
    PanelLayout *m_alternates;
    PanelText *m_text;
    PanelText *m_alternateText;
    char (*m_labels)[128];
    void *m_image;
    int m_count;

    GaragePanelEntries(int count);
    void setEntry(int index, int id, const void *arg, const char *label);
    void *entries() const { return m_entries; }
    void *layouts() const { return m_layouts; }
    void *image() const { return m_image; }
};

} // namespace gt2k_menu

#endif
