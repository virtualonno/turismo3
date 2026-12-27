#ifndef GT3_CORE_MENU_CONNECT_STATUS_H
#define GT3_CORE_MENU_CONNECT_STATUS_H

#include "core/menu/object.h"

namespace gt2k_menu {

class ConnectStatus : public Item {
protected:
    Item *m_entries[8];
    Item *m_entryIcon;
    Item *m_messageIcon;

public:
    ConnectStatus(const void *data, const void *arg);
    virtual ~ConnectStatus();
    virtual void onUpdate();
    virtual void onDraw();
};

} // namespace gt2k_menu

#endif
