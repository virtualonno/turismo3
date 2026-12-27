#ifndef GT3_CORE_MENU_MEMORYCARD_WARNING_CONTROL_H
#define GT3_CORE_MENU_MEMORYCARD_WARNING_CONTROL_H

#include "core/menu/control_base.h"
#include "core/menu/page_manager.h"
#include "core/menu/render_base.h"

namespace gt2k_menu {

// Port argument of each card slot; a port has four multitap slots.
enum { CardPort1 = 0, CardPort2 = 4 };

// Result of checkMcCardForSave.
enum CardSaveCheck { CardCanSave = 0, CardMissing = 1, CardFull = 2 };

int checkMcCardForSave(int port, int needClusters);

// The start-up screen shown while neither memory card can take the game save.
class MemorycardWarningControl : public ControlBase {
public:
    RenderBase m_render;
    PageManager m_pages;

    MemorycardWarningControl() : m_pages(this) {}

    void runInput();
};

} // namespace gt2k_menu

#endif
