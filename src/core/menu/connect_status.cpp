#include "core/menu/operator_base.h"
#include "core/system/link_protocol.h"
#include "core/menu/operator_list.h"
#include "core/menu/connect_status.h"
#include "core/system/link_client.h"
#include "core/system/pdistd_print_format.h"

pdi1394 *currentPortMap();

namespace gt2k_menu {

ConnectStatus::ConnectStatus(const void *data, const void *arg) : Item(data, arg) {
    char buf[64];
    for (int i = 0; i < 8; ++i) {
        pdistd::sprintf(buf, "entry_no_%d", i + 1);
        m_entries[i] = new Item(buf, arg);
    }
    m_entryIcon = new Item("entry", arg);
    m_messageIcon = new Item("message", arg);
}

ConnectStatus::~ConnectStatus() {
    if (m_messageIcon != 0) {
        delete m_messageIcon;
        m_messageIcon = 0;
    }
    if (m_entryIcon != 0) {
        delete m_entryIcon;
        m_entryIcon = 0;
    }
    for (int i = 0; i < 8; i++) {
        if (m_entries[i] != 0) {
            delete m_entries[i];
            m_entries[i] = 0;
        }
    }
}

void ConnectStatus::onUpdate() {
    for (int i = 0; i < 8; i++) {
        if (m_entries[i] != 0) {
            m_entries[i]->onUpdate();
        }
    }
    if (m_entryIcon != 0) {
        m_entryIcon->onUpdate();
    }
    if (m_messageIcon != 0) {
        m_messageIcon->onUpdate();
    }
}

// Draws an entry for each console on the link, the icon over each connected one,
// and the message while one is still missing.
void ConnectStatus::onDraw() {
    pdi1394 *port = currentPortMap();
    LinkSnapshot snapshot;
    readLinkSnapshot(&snapshot);
    int total = snapshot.nodeCount;
    int connected = port->pollConnection();
    int i;
    for (i = 0; i < total; i++) {
        if (m_entries[i] != 0) {
            m_entries[i]->onDraw();
        }
    }
    for (i = 0; i < connected; i++) {
        if (m_entryIcon != 0 && m_entries[i] != 0) {
            m_entryIcon->m_posX.setPosition(m_entries[i]->m_posX.getPosition());
            m_entryIcon->m_posY.setPosition(m_entries[i]->m_posY.getPosition());
            m_entryIcon->onDraw();
        }
    }
    if (m_messageIcon != 0 && connected < total) {
        m_messageIcon->onDraw();
    }
}

} // namespace gt2k_menu
