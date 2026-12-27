#ifndef GT3_CORE_MENU_FREE_AGENT_H
#define GT3_CORE_MENU_FREE_AGENT_H

#include "core/menu/object.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

// Frees a block of menu memory together with the object it is attached to.
class FreeAgent : public Object {
    void *m_data;

public:
#ifdef GT3_FREE_AGENT_OUT_OF_LINE
    FreeAgent(void *data);
#else
    FreeAgent(void *data) : m_data(data) {}
#endif
    virtual ~FreeAgent();
};

} // namespace gt2k_menu

#endif
