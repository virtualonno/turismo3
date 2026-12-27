#include "core/menu/button_entry.h"
#include "core/menu/garage_panel_entries.h"
#include "core/system/audio_rpc.h"
#include "core/system/heap_operations.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/smart_index_double_range.h"

extern void *currentMenuHeapAddress();

namespace gt2k_menu {

GaragePanelEntries::GaragePanelEntries(int count) {
    m_count = count;
    unsigned int total = static_cast<unsigned int>(count * 712);
    if (total == 0) {
        total = 16;
    }
    unsigned char *buf = static_cast<unsigned char *>(pdistdAllocatorAllocate(currentMenuHeapAddress(), total, 16));
    for (unsigned int i = 0; i < total; ++i) {
        buf[i] = 0;
    }
    m_entries = reinterpret_cast<ButtonEntry **>(buf);
    unsigned char *p = buf + m_count * 4;
    m_storage = reinterpret_cast<ButtonEntry *>(p);
    m_image = buf;
    p += m_count * 332;
    m_layouts = reinterpret_cast<PanelLayout *>(p);
    p += m_count * 108;
    m_alternates = reinterpret_cast<PanelLayout *>(p);
    p += m_count * 108;
    m_text = reinterpret_cast<PanelText *>(p);
    p += m_count * 16;
    m_alternateText = reinterpret_cast<PanelText *>(p);
    p += m_count * 16;
    m_labels = reinterpret_cast<char (*)[128]>(p);
}

void GaragePanelEntries::setEntry(int index, int id, const void *arg, const char *label) {
    const PanelLayout *layout = static_cast<const PanelLayout *>(arg);
    m_storage[index] = *reinterpret_cast<const ButtonEntry *>(id);
    m_entries[index] = &m_storage[index];
    char *name = m_labels[index];
    if (label)
        strcpy(name, label);
    else
        strcpy(name, "(null)");
    m_layouts[index] = *layout;
    if (layout->flags & 4) {
        m_text[index] = *layout->text;
        m_layouts[index].text = &m_text[index];
        m_text[index].label = name;
    }
    if (layout->flags & 8) {
        const PanelLayout *alt = layout->alternate;
        m_alternates[index] = *alt;
        if (alt->flags & 4) {
            m_alternateText[index] = *alt->text;
            m_alternates[index].text = &m_alternateText[index];
            m_alternateText[index].label = name;
        }
        m_layouts[index].alternate = &m_alternates[index];
    }
}

} // namespace gt2k_menu
