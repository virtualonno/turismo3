#ifdef __GNUG__
#pragma implementation "key_config_item.h"
#endif
#define GT3_EMIT_SMART_INDEX_VTABLE
#include "core/menu/operator_base.h"
#include "core/menu/smart_index.h"
namespace gt2k_menu {
typedef char SmartIndexIntFirst[sizeof(SmartIndexT<int>)];
}
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/key_config_item.h"
#include "core/garage/garage_records.h"
#include "core/graphics/pgl.h"
#include "core/menu/anchored_quad.h"
#include "core/menu/item_state.h"
#include "core/menu/option_control.h"
#include "core/menu/page_manager.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"

extern "C" {
float *allocateHudVertices(int count);
void submitHudStrip(float *vertices, void *normals, void *colors, void *texCoords, int count);
}

struct KeyConfigOwnerFlagView {
    unsigned char pad[256];
    int value;
};

int menuControlSelectUpOrLeft(unsigned, unsigned long);
int menuControlSelectDownOrRight(unsigned, unsigned long);
void playMenuSe(int soundId);

namespace gt2k_menu {

void clipBoxTop(float x, float w);
void restoreClip();

const char *keyPictureNames[] = {
    "cross_lr", "ana_l_lr", "ana_r_lr", "ana_l_u", "ana_l_d", "ana_l_l", "ana_l_r",
    "ana_r_u", "ana_r_d", "ana_r_l", "ana_r_r", "maru", "batu", "sankaku", "sikaku", "r1",
    "r2", "l1", "l2", "start", "usb_steer", "usb_l1", "usb_l2", "usb_l3", "usb_r1",
    "usb_r2", "usb_r3", "usb_accel", "usb_brake", KEY_PICTURE_NAMES_TAIL,
};
const char *primaryRowNames[10] = {
    "steering_1", "acceleration_1", "brake_1", "back_1", "side_brake_1", "shift_up_1",
    "shift_down_1", "rear_view_1", "change_view_1", "default_1",
};
const char *secondaryRowNames[10] = {
    "steering_2", "acceleration_2", "brake_2", "back_2", "side_brake_2", "shift_up_2",
    "shift_down_2", "rear_view_2", "change_view_2", "default_2",
};
const char *wheelRowNames[7] = {
    "back", "side_brake", "shift_up", "shift_down", "rear_view", "change_view", "default_1",
};

// The pictures each kind of row scrolls through, as indices into keyPictureNames.
static const int steerCross[] = { 0 };
static const int steerSticks[] = { 1, 2 };
#if !GT3_REVISED_CONTROLLER_AXES
static const int restoreDefaults[] = { 30 };
#else
static const int restoreDefaults[] = { 34 };
#endif
static const int digitalButtons[] = { 11, 12, 13, 14, 15, 16, 17, 18 };
static const int analogButtons[] = { 11, 12, 13, 14, 15, 16, 17, 18, 3, 4, 5, 6, 7, 8, 9, 10 };
static const int viewButtons[] = { 11, 12, 13, 14, 15, 16, 17, 18 };
static const int wheelButtons[] = { 21, 24, 22, 25, 26, 29 };
#if GT3_REVISED_CONTROLLER_AXES
static const int faceWheelButtons[] = { 30, 31, 32, 33, 21, 24, 22, 25, 23, 26 };
#endif

#define KEY_ROW(keys) { keys, sizeof(keys) / sizeof(keys[0]) }
static const KeyConfigRowTableEntry digitalRows[] = {
    KEY_ROW(steerCross),
    KEY_ROW(digitalButtons), KEY_ROW(digitalButtons), KEY_ROW(digitalButtons), KEY_ROW(digitalButtons),
    KEY_ROW(digitalButtons), KEY_ROW(digitalButtons), KEY_ROW(digitalButtons), KEY_ROW(digitalButtons),
    KEY_ROW(restoreDefaults),
};
static const KeyConfigRowTableEntry analogRows[] = {
    KEY_ROW(steerSticks),
    KEY_ROW(analogButtons), KEY_ROW(analogButtons), KEY_ROW(analogButtons),
    KEY_ROW(analogButtons), KEY_ROW(analogButtons), KEY_ROW(analogButtons),
    KEY_ROW(viewButtons), KEY_ROW(viewButtons),
    KEY_ROW(restoreDefaults),
};
static const KeyConfigRowTableEntry wheelRows[] = {
    KEY_ROW(wheelButtons), KEY_ROW(wheelButtons), KEY_ROW(wheelButtons),
    KEY_ROW(wheelButtons), KEY_ROW(wheelButtons), KEY_ROW(wheelButtons),
    KEY_ROW(restoreDefaults),
};
#if GT3_REVISED_CONTROLLER_AXES
static const KeyConfigRowTableEntry faceWheelRows[] = {
    KEY_ROW(faceWheelButtons), KEY_ROW(faceWheelButtons), KEY_ROW(faceWheelButtons),
    KEY_ROW(faceWheelButtons), KEY_ROW(faceWheelButtons), KEY_ROW(faceWheelButtons),
    KEY_ROW(restoreDefaults),
};
#endif
#undef KEY_ROW

// By device type. The Japanese release knows neither of the wheels with face buttons.
const KeyConfigRowTableEntry *keyConfigRowTables[5] = {
    digitalRows, analogRows, KEY_CONFIG_ROW_TABLES_TAIL,
};

static const int padKeyIds[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 10 };
static const int wheelKeyIds[7] = { 3, 4, 5, 6, 7, 8, 10 };

void reloadBindings(KeyConfigItem *item);
void refreshKeyDevice(KeyConfigItem *item);
void drawKeyRow(KeyConfigItem *item, int row);

static inline StatusGrid *bindings(KeyConfigItem *item) {
    return reinterpret_cast<StatusGrid *>(item->m_status + 0x1490);
}

// Japan infers wheel mode from the device type. The export constructors take a separate flag.
static inline int wheelDevice(KeyConfigItem *item, int device) {
#if !GT3_REVISED_CONTROLLER_AXES
    if (device == 5) return 0;
    if (device >= 2) return 1;
    return 0;
#else
    return item->isWheel();
#endif
}

static inline int wheelDevice(KeyConfigItem *item) {
#if !GT3_REVISED_CONTROLLER_AXES
    if (item->m_deviceType == 5) return 0;
    return item->m_deviceType >= 2;
#else
    return item->isWheel();
#endif
}

KeyConfigItem::KeyConfigItem KEY_CONFIG_CTOR_PARAMS(owner, arg, data, input, panel, page, device, player, active)
    : Item((int)arg, (int)data), m_playerIndex(player), m_status((unsigned char *)owner),
      KEY_CONFIG_DEVICE_INIT(device), m_input((KeyConfigInput *)input),
      m_pageManager((PageManager *)panel), m_blinkTimer(0.0f), m_lockTimer(3), m_active(active) {
    const PageResources *resources = (const PageResources *)page;
    m_count = !wheelDevice(this, device) ? 10 : 7;
    m_keyIds = !wheelDevice(this, device) ? const_cast<int *>(padKeyIds) : const_cast<int *>(wheelKeyIds);
    m_resetRowIndex = !wheelDevice(this, device) ? 9 : 6;
    m_rowIndex.setValue(0);
    m_rowIndex.setRange(0, m_count);
    m_rowIndex.setClamp(WrapIndex);

    enum { ResetPicture = KeyCount == 31 ? 30 : 34 };
    int i;
    for (i = 0; i < KeyCount; ++i) {
        if (active || i != ResetPicture) {
            ResourceChild *child = resources->hiddenChild(keyPictureNames[i]);
            if (child)
                m_keyItems[i] = new Item(child, resources);
            else
                m_keyItems[i] = 0;
        } else {
            m_keyItems[i] = 0;
        }
    }
    refreshKeyDevice(this);
    for (i = 0; i < m_count; ++i) {
        const char *name = wheelDevice(this, m_deviceType) ? wheelRowNames[i] :
                           !m_playerIndex ? primaryRowNames[i] : secondaryRowNames[i];
        if (active || i != m_resetRowIndex)
            reinterpret_cast<ItemState *>(&m_rowItems[i])->setResourceByName(name, resources);
    }
    int &delay = m_confirmDelay;
    if (m_active) {
        reinterpret_cast<ItemState *>(&m_bad)->setResourceByName("bad", resources);
        reinterpret_cast<ItemState *>(&m_warning)->setResourceByName("warning", resources);
        reinterpret_cast<ItemState *>(&m_left)->setResourceByName("arrow_l", resources);
        reinterpret_cast<ItemState *>(&m_right)->setResourceByName("arrow_r", resources);
        delay = 0;
        // Paired with the clear in ~KeyConfigItem.
        *reinterpret_cast<int *>(reinterpret_cast<char *>(m_pageManager) + 2888) = 1;
    } else {
        delay = 1;
    }
    reloadBindings(this);
    if (wheelDevice(this, m_deviceType) || m_playerIndex == 0)
        reinterpret_cast<OptionControl *>(m_status)->pushPrimary(this);
    else if (m_playerIndex == 1)
        reinterpret_cast<OptionControl *>(m_status)->pushSecondary(this);
    setPageMode(1);
}

KeyConfigItem::~KeyConfigItem() {
    for (int i = 0; i < KeyCount; ++i) delete m_keyItems[i];
    if (wheelDevice(this) || m_playerIndex == 0)
        reinterpret_cast<OptionControl *>(m_status)->popPrimary();
    else if (m_playerIndex == 1)
        reinterpret_cast<OptionControl *>(m_status)->popSecondary();
    *reinterpret_cast<int *>(reinterpret_cast<char *>(m_pageManager) + 2888) = 0;
}

#if GT3_REVISED_CONTROLLER_AXES
int KeyConfigItem::isWheel() {
    return m_wheelFlag;
}
#endif

// US and Europe query the wheel flag here and ignore the answer; Japan, which has
// no wheel flag, only reads the table.
int KeyConfigItem::getKeyId(int row) {
#if GT3_REVISED_CONTROLLER_AXES
    isWheel();
#endif
    return m_keyIds[row];
}

void reloadBindings(KeyConfigItem *item) {
    if (item->m_deviceType == 5) return;
    for (int i = 0; i < item->m_count; ++i) {
        item->m_rows[i].setRange(0, keyConfigRowTables[item->m_deviceType][i].count);
        int reset = item->m_resetRowIndex;
        item->m_rows[i].setClamp(ClampIndex);
        if (i < reset) {
            StatusGrid *grid = bindings(item);
            int j;
            for (j = 0; j < keyConfigRowTables[item->m_deviceType][i].count; ++j) {
                if (keyConfigRowTables[item->m_deviceType][i].values[j] ==
                    grid->get(item->m_deviceType, item->m_playerIndex, item->getKeyId(i))) break;
            }
            if (j < keyConfigRowTables[item->m_deviceType][i].count)
                item->m_rows[i].setValue(j);
        } else item->m_rows[i].setValue(0);
        item->m_springs[i].setPosition(item->m_targetValues[i] = static_cast<float>(item->m_rows[i].rawValue()));
    }
}

int KeyConfigItem::getRowAction(int row) {
    switch (m_deviceType) {
    case 5:
        return 0;
    default:
        return keyConfigRowTables[m_deviceType][row].values[m_rows[row].rawValue()];
    }
}

static inline void disconnectDevice(KeyConfigItem *item) {
    if (item->m_deviceType != 5 && item->hasKeyConflict())
        bindings(item)->resetRow(item->m_deviceType, item->m_playerIndex);
    item->m_deviceType = 5;
}

static inline void refreshPadDevice(KeyConfigItem *item) {
    switch (item->m_input->m_padType & 31) {
    case 4: item->m_deviceType = 0; break;
    case 7: case 8: item->m_deviceType = 1; break;
    default: disconnectDevice(item); break;
    }
}

// Japan leaves a wheel item's device type alone; the export releases re-read the
// wheel type from the status pad on every refresh.
void refreshKeyDevice(KeyConfigItem *item) {
#if !GT3_REVISED_CONTROLLER_AXES
    int wheel = wheelDevice(item);
    int previous = item->m_deviceType;
    if (wheel) return;
    if ((item->m_input->m_padType & 31) == 4) {
        item->m_deviceType = 0;
    } else {
        refreshPadDevice(item);
    }
#else
    KeyConfigInput *pad;
    if (item->m_playerIndex != 1) pad = reinterpret_cast<KeyConfigInput *>(item->m_status);
    else pad = reinterpret_cast<KeyConfigInput *>(item->m_status + 308);
    int previous = item->m_deviceType;
    if (item->isWheel()) {
        switch ((pad->m_padType >> 5) & 7) {
        case 1: item->m_deviceType = 2; break;
        case 3: item->m_deviceType = 3; break;
        default: disconnectDevice(item); break;
        }
    } else {
        refreshPadDevice(item);
    }
#endif
    if (previous != item->m_deviceType) reloadBindings(item);
}

void KeyConfigItem::onUpdate() {
    Item::onUpdate();
    m_blinkTimer -= 1.0f / VideoFrameRate;
    if (m_blinkTimer < 0.0f) {
        m_blinkTimer = 0.5f;
    }
    for (int i = 0; i < m_count; i++) {
        m_springs[i].lerp(m_targetValues[i] = static_cast<float>(m_rows[i].rawValue()), 0.3f);
    }
}

static inline bool isShift(int action) { return action == 5 || action == 6; }

static inline bool isSideBrake(int action) { return action == 9 || action == 10; }

// Reports whether another row already uses an action that cannot share a control with this one.
int KeyConfigItem::rowConflicts(int row) {
    int action = getRowAction(row);
    for (int i = 0; i < m_count; ++i) {
        if (getKeyId(i) == 10)
            continue;
        if (i == row)
            continue;
        int other = getRowAction(i);
        if (action == other)
            return 1;
        if (action == 1 && isShift(other))
            return 1;
        if (action == 2 && isSideBrake(other))
            return 1;
        if (isShift(action) && other == 1)
            return 1;
        if (isSideBrake(action) && other == 2)
            return 1;
    }
    return 0;
}

int KeyConfigItem::hasKeyConflict() {
    for (int i = 0; i < m_count; i++) {
        if (getKeyId(i) != 10) {
            if (rowConflicts(i) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

static inline float itemX(const Item &item) { return item.m_posX.getPosition(); }
static inline float itemY(const Item &item) { return item.m_posY.getPosition(); }
static inline float itemWidth(const Item &item) { return item.m_scaleX; }
static inline float itemHeight(const Item &item) { return item.m_scaleY; }
static inline void setColorAlpha(float *color, float alpha) { color[3] = alpha; }

// Draws one row: its label, the highlight and conflict mark, the sliding buttons and the arrows.
void drawKeyRow(KeyConfigItem *item, int row) {
    if (item->m_deviceType == 5)
        return;
    item->m_rowItems[row].onDraw();
    if (item->m_active && item->m_rowIndex.rawValue() == row) {
        pglEnable(6);
        pglAlphaFunc(72, 1.0f);
        float *vertices = allocateHudVertices(3);
        buildAnchoredQuad(item, vertices, itemX(item->m_rowItems[row]), itemY(item->m_rowItems[row]),
                          itemWidth(item->m_rowItems[row]), itemHeight(item->m_rowItems[row]));
        pglColor4f(item->m_blinkTimer, item->m_blinkTimer, item->m_blinkTimer, 1.0f);
        submitHudStrip(vertices, 0, 0, 0, 4);
    }
    if (item->m_active && item->rowConflicts(row)) {
        item->m_bad.m_posX.setPosition(itemX(item->m_rowItems[row]));
        item->m_bad.m_posY.setPosition(itemY(item->m_rowItems[row]));
        item->m_bad.Item::onDraw();
    }
    float originX = 0.0f, originY = 0.0f;
    const Transitive *anchor = item->m_anchor;
    if (anchor) {
        originX = anchor->m_posX.getPosition();
        originY = anchor->m_posY.getPosition();
    }
    clipBoxTop(itemX(item->m_rowItems[row]) + originX, itemWidth(item->m_rowItems[row]));
    for (int i = 0; i < keyConfigRowTables[item->m_deviceType][row].count; ++i) {
        if (i < item->m_rows[row].rawValue() - 1)
            continue;
        if (i > item->m_rows[row].rawValue() + 1)
            continue;
        float x = itemX(item->m_rowItems[row]) + originX +
                  itemWidth(item->m_rowItems[row]) * (i - item->m_springs[row].getPosition());
        float y = itemY(item->m_rowItems[row]) + originY;
        int key = keyConfigRowTables[item->m_deviceType][row].values[i];
#if GT3_REVISED_CONTROLLER_AXES
        // A Jaguar wheel shows its own pictures for the six shoulder buttons.
        if (item->isWheel() && item->m_deviceType == 3) {
            if (key == 21) key = 35;
            else if (key == 22) key = 36;
            else if (key == 23) key = 37;
            else if (key == 24) key = 38;
            else if (key == 25) key = 39;
            else if (key == 26) key = 40;
        }
#endif
        Item *picture = item->m_keyItems[key];
        if (picture) {
            picture->m_posX.setPosition(x);
            picture->m_posY.setPosition(y);
            picture->onDraw();
        }
    }
    restoreClip();
    if (item->m_active && item->m_rowIndex.rawValue() == row &&
        item->m_rows[row].getMax() - item->m_rows[row].getMin() >= 2) {
        float x = itemX(item->m_rowItems[row]);
        float y = itemY(item->m_rowItems[row]);
        float width = itemWidth(item->m_rowItems[row]);
        if (item->m_rows[row].getMin() < item->m_rows[row].rawValue()) {
            item->m_left.m_posX.setPosition(x - width * 0.5f - itemWidth(item->m_left));
            item->m_left.m_posY.setPosition(y);
            setColorAlpha(item->m_left.m_colors[0], item->m_blinkTimer);
            setColorAlpha(item->m_left.m_colors[1], item->m_blinkTimer);
            setColorAlpha(item->m_left.m_colors[2], item->m_blinkTimer);
            setColorAlpha(item->m_left.m_colors[3], item->m_blinkTimer);
            item->m_left.Item::onDraw();
        }
        if (item->m_rows[row].rawValue() < item->m_rows[row].getMax() - 1) {
            // The right arrow also steps out by the left arrow's width.
            item->m_right.m_posX.setPosition(x + width * 0.5f + itemWidth(item->m_left));
            item->m_right.m_posY.setPosition(y);
            setColorAlpha(item->m_right.m_colors[0], item->m_blinkTimer);
            setColorAlpha(item->m_right.m_colors[1], item->m_blinkTimer);
            setColorAlpha(item->m_right.m_colors[2], item->m_blinkTimer);
            setColorAlpha(item->m_right.m_colors[3], item->m_blinkTimer);
            item->m_right.Item::onDraw();
        }
    }
}

void drawKeyConfig(KeyConfigItem *item) {
    item->Item::onDraw();
    if (!item->m_input->m_connected) return;
#if GT3_REVISED_CONTROLLER_AXES
    if (item->isWheel() && item->m_deviceType == 5) return;
#endif
    int &delay = item->m_confirmDelay;
    if (delay > 0) {
        --delay;
        return;
    }
    for (int i = 0; i < item->m_count; ++i)
        drawKeyRow(item, i);
    if (item->hasKeyConflict()) {
        if (wheelDevice(item) || (item->m_input->m_padType & 31) == 4 ||
            (item->m_input->m_padType & 31) == 7 || (item->m_input->m_padType & 31) == 8) {
            item->m_warning.Item::onDraw();
        }
    }
}

static inline int stepBinding(SmartIndexT<int> &index, int direction) {
    return index.move(direction);
}

static inline int wheelDeviceUpdate(KeyConfigItem *item) {
#if !GT3_REVISED_CONTROLLER_AXES
    if (item->m_deviceType == 5) return 0;
    int wheel = 0;
    if (item->m_deviceType >= 2) wheel = 1;
    return wheel;
#else
    return item->isWheel();
#endif
}

void KeyConfigItem::update() {
    if (m_playerIndex == 1 && !wheelDeviceUpdate(this) && !m_input->m_connected) {
        refreshKeyDevice(this);
        return;
    }
    if (m_lockTimer > 0) --m_lockTimer;
    refreshKeyDevice(this);
    if (m_active) {
        int moved = 0;
        if (menuControlSelectUpOrLeft(reinterpret_cast<unsigned>(m_input), 0))
            moved = stepBinding(m_rowIndex, -1);
        else if (menuControlSelectDownOrRight(reinterpret_cast<unsigned>(m_input), 0))
            moved = stepBinding(m_rowIndex, 1);
        else if (menuControlSelectUpOrLeft(reinterpret_cast<unsigned>(m_input), 1))
            moved = stepBinding(m_rows[m_rowIndex.rawValue()], -1);
        else if (menuControlSelectDownOrRight(reinterpret_cast<unsigned>(m_input), 1))
            moved = stepBinding(m_rows[m_rowIndex.rawValue()], 1);
        else if (m_input->m_confirmA && m_rowIndex.rawValue() == m_resetRowIndex && m_deviceType != 5) {
            bindings(this)->resetRow(m_deviceType, m_playerIndex);
            reloadBindings(this);
            ::playMenuSe(3);
        }
        if (moved) {
            m_blinkTimer = 0.5f;
            ::playMenuSe(3);
        }
        for (int i = 0; i < m_count; ++i) {
            StatusGrid *grid = bindings(this);
            if (getKeyId(i) != 10 && m_deviceType != 5)
                grid->set(m_deviceType, m_playerIndex, getKeyId(i), getRowAction(i));
        }
    }
}

void KeyConfigItem::handleConfirm(KeyConfigItem *other) {
    if (m_lockTimer > 0) {
        return;
    }
    int valid = 0;
#if !GT3_REVISED_CONTROLLER_AXES
    // Japan v1.01 has no rule of its own for steering wheels.
    const bool wheel = false;
#else
    const bool wheel = isWheel();
#endif
    if (wheel) {
        if (m_deviceType == 5 || !hasKeyConflict()) {
            valid = 1;
        }
    } else if (!hasKeyConflict() && m_deviceType != 5) {
        if (other == 0 || other->m_deviceType == 5) {
            valid = 1;
        } else {
            valid = !other->hasKeyConflict();
        }
    }
    KeyConfigInput *in = m_input;
    if (in->m_confirmA && m_rowIndex.rawValue() != m_resetRowIndex) {
        if (valid) {
            m_pageManager->setSuspended();
        } else {
            ::playMenuSe(4);
        }
    } else if (in->m_confirmB) {
        if (valid) {
            m_pageManager->setSuspended();
        } else {
            ::playMenuSe(4);
        }
    }
}

} // namespace gt2k_menu

int keyConfigOwnerFlag(unsigned int param_0) {
    return reinterpret_cast<const KeyConfigOwnerFlagView *>(param_0)->value;
}
