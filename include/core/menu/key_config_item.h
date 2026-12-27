#ifndef GT3_CORE_MENU_KEY_CONFIG_ITEM_H
#define GT3_CORE_MENU_KEY_CONFIG_ITEM_H

#include "gt3/edition.h"

#include "core/menu/menu_spring.h"
#include "core/menu/object.h"
#include "core/menu/smart_index.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

class PageManager;

struct KeyConfigRowTableEntry {
    const int *values;
    int count;
};

struct KeyConfigInput {
    unsigned char pad_0x00[0x10];
    int m_connected;
    int m_padType;
    unsigned char pad_0x18[0xe8 - 0x18];
    int m_confirmA;
    int m_confirmB;
};

class KeyConfigItem : public Item {
public:
    int m_playerIndex;
    unsigned char *m_status;
    int m_deviceType;
#if GT3_REVISED_CONTROLLER_AXES
    int m_wheelFlag;
#endif
    KeyConfigInput *m_input;
    PageManager *m_pageManager;
    int m_count;
    int *m_keyIds;
#if GT3_REVISED_CONTROLLER_AXES
    enum { KeyCount = 41 };
#else
    enum { KeyCount = 31 };
#endif
    Item *m_keyItems[KeyCount];
    Item m_rowItems[10];
    int m_resetRowIndex;
    SmartIndexT<int> m_rowIndex;
    SmartIndexT<int> m_rows[10];
    float m_targetValues[10];
    MenuSpring m_springs[10];
    float m_blinkTimer;
    Item m_left, m_right, m_bad, m_warning;
    int m_lockTimer;
    int m_confirmDelay;
    int m_active;

#if !GT3_REVISED_CONTROLLER_AXES
    KeyConfigItem(void *owner, unsigned int arg3, void *data, void *target,
                  void *panel, unsigned int arg1, int flagA, int flagB, int flagC);
#else
    KeyConfigItem(void *owner, unsigned int arg3, void *data, void *target,
                  void *panel, unsigned int arg1, int flagA, int flagB, int flagC, int flagD = 0);
#endif
    virtual ~KeyConfigItem();

#if GT3_REVISED_CONTROLLER_AXES
    int isWheel();
#endif
    int getKeyId(int row);
    int hasKeyConflict();
    int rowConflicts(int row);
    int getRowAction(int row);
    void onUpdate();
    virtual void onDraw() __asm__("drawKeyConfig__9gt2k_menuPQ29gt2k_menu13KeyConfigItem");
    void update();
    void handleConfirm(KeyConfigItem *other);
};

extern const KeyConfigRowTableEntry *keyConfigRowTables[];

#if GT3_REVISED_CONTROLLER_AXES
#define KEY_PICTURE_NAMES_TAIL \
    "usb_nil", "sankaku", "batu", "sikaku", "maru", "default_item", \
    "jaguar_l1", "jaguar_l2", "jaguar_l3", "jaguar_r1", "jaguar_r2", "jaguar_r3"
#define KEY_CONFIG_ROW_TABLES_TAIL wheelRows, faceWheelRows, faceWheelRows
#define KEY_CONFIG_CTOR_PARAMS(owner, arg, data, input, panel, page, device, player, active) \
    (void *owner, unsigned arg, void *data, void *input, void *panel, unsigned page, int device, int player, int active, int wheel)
#define KEY_CONFIG_DEVICE_INIT(device) m_deviceType(device), m_wheelFlag(wheel)
#else
#define KEY_PICTURE_NAMES_TAIL "usb_nil", "default_item"
#define KEY_CONFIG_ROW_TABLES_TAIL wheelRows
#define KEY_CONFIG_CTOR_PARAMS(owner, arg, data, input, panel, page, device, player, active) \
    (void *owner, unsigned arg, void *data, void *input, void *panel, unsigned page, int device, int player, int active)
#define KEY_CONFIG_DEVICE_INIT(device) m_deviceType(device)
#endif

} // namespace gt2k_menu

#endif
