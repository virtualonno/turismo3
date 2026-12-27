#include "core/menu/calibration_item.h"
#include "core/menu/item_state.h"
#include "core/system/control_registry.h"
#include "core/system/virtual_slot.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/menu_vtable_slots.h"

extern "C" {
void *rtti_tf_Item() __asm__("__tfQ29gt2k_menu4Item");
extern int rtti_ti_Item[3] __asm__("__tiQ29gt2k_menu4Item");
void slot_tf_CalibrationItem() __asm__("__tfQ29gt2k_menu15CalibrationItem");
void slot_dtor_CalibrationItem() __asm__("_$_Q29gt2k_menu15CalibrationItem");
void slot_updateRange_CalibrationItem() __asm__("updateRange__Q29gt2k_menu15CalibrationItem");
void slot_onDraw_CalibrationItem() __asm__("onDraw__Q29gt2k_menu15CalibrationItem");
}

void setWheelCalibrationEnabled(unsigned, unsigned, unsigned, unsigned);

namespace wheel { int consumeResult(int index); }

void setWheelSteerMin(unsigned, unsigned, unsigned, unsigned);
void setWheelSteerMax(unsigned, unsigned, unsigned, unsigned);
void setWheelSteerCenter(unsigned, unsigned, unsigned, unsigned);
void setWheelThrottleMin(unsigned, unsigned, unsigned, unsigned);
void setWheelThrottleMax(unsigned, unsigned, unsigned, unsigned);
void setWheelBrakeMin(unsigned, unsigned, unsigned, unsigned);
void setWheelBrakeMax(unsigned, unsigned, unsigned, unsigned);

namespace gt2k_menu {

extern int calibrationResult;
extern int calibrationCount;

CalibrationItem::CalibrationItem(void *name, void *resources, void *menu, void *settingsBase,
                                 int portIndex, int deviceType, void *axisIndex)
    : Item(name, resources),
      owner(menu),
      config(static_cast<char *>(settingsBase)),
      port(portIndex),
      type(deviceType),
      axis(reinterpret_cast<int>(axisIndex)),
      minimumSpan(64) {
    unsigned cfg = settingsIn(static_cast<char *>(settingsBase));
    if (++calibrationCount == 1) calibrationResult = wheel::consumeResult(port != 0);
    Control::enabled = 0;
    setWheelCalibrationEnabled(cfg, port, type, 0);
    if (port == 0)
        controlRegistry.add(&input, 10);
    else
        controlRegistry.add(&input, 11);
    switch (axis) {
    case 0:
        low = 512;
        high = 512;
        center = 512;
        origin = m_posX.position;
        extent = m_scaleX;
        break;
    case 1:
        low = getWheelSteerMin(cfg, port, type);
        high = getWheelSteerMax(cfg, port, type);
        center = 512;
        origin = m_posX.position;
        extent = m_scaleX;
        reinterpret_cast<ItemState *>(&pinch)->setResourceByName(
            "pinch", reinterpret_cast<const PageResources *>(resources));
        break;
    case 2:
    case 3:
        low = 255;
        high = 0;
        center = 128;
        origin = m_posY.position + m_scaleY * 0.5f;
        extent = m_scaleY;
        break;
    }
}

int calibrationResult = 0;
int calibrationCount = 0;

CalibrationItem::~CalibrationItem() {
    unsigned cfg = settings();
    if (--calibrationCount == 0) {
        int result = wheel::consumeResult(port != 0);
        setWheelCalibrationEnabled(cfg, port, type, calibrationResult == result);
    }
    controlRegistry.remove(&input);
    Control::enabled = 0;
    if (!calibrationCount) Control::enabled = 1;
}

void CalibrationItem::updateRange() {
    Item::onUpdate();
    unsigned cfg = settings();
    switch (axis) {
    case 0:
        if (expand(input.pressure[0])) {
            setWheelSteerMin(cfg, low, port, type);
            setWheelSteerMax(cfg, high, port, type);
        }
        break;
    case 1:
        center = input.pressure[0];
        setWheelSteerCenter(cfg, center, port, type);
        break;
    case 3:
        if (expand(input.pressure[2])) {
            setWheelBrakeMin(cfg, low, port, type);
            setWheelBrakeMax(cfg, high, port, type);
        }
        break;
    case 2:
        if (expand(input.pressure[1])) {
            setWheelThrottleMin(cfg, low, port, type);
            setWheelThrottleMax(cfg, high, port, type);
        }
        break;
    }
}

void CalibrationItem::onDraw() {
    float x = m_posX.getPosition();
    float pinchY = m_posY.getPosition();
    float y = pinchY;
    float width = m_scaleX;
    float height = m_scaleY;
    switch (axis) {
    case 0: {
        float left = barX(low);
        float right = barX(high);
        x = (left + right) * 0.5f;
        width = right - left;
        break;
    }
    case 1: {
        float left = barX(low);
        float right = barX(high);
        x = (left + right) * 0.5f;
        width = right - left;
        pinch.m_posX.setPosition(barX(center));
        pinch.m_posY.setPosition(pinchY);
        break;
    }
    case 2:
    case 3: {
        float bottom = barY(low);
        float top = barY(high);
        y = (bottom + top) * 0.5f;
        height = top - bottom;
        break;
    }
    }
    m_posX.setPosition(x);
    m_posY.setPosition(y);
    m_scaleX = width;
    m_scaleY = height;
    Item::onDraw();
    if (axis == 1) pinch.Item::onDraw();
}

} // namespace gt2k_menu

extern const VirtualSlot calibrationItemVtable[9] __asm__("_vt$Q29gt2k_menu15CalibrationItem");
extern const VirtualSlot calibrationItemVtable[9] = {
    VIRTUAL_SLOT(tf_CalibrationItem),
    VIRTUAL_SLOT(dtor_CalibrationItem),
    VIRTUAL_SLOT(updateRange_CalibrationItem),
    VIRTUAL_SLOT(onDraw_CalibrationItem),
    VIRTUAL_SLOT(onEvent_Object),
    VIRTUAL_SLOT(startItemScript),
    VIRTUAL_SLOT(onScaleHook_Image),
    VIRTUAL_SLOT(onStartHook_Transitive),
    VIRTUAL_SLOT(onEndHook_Transitive),
};

__asm__(".comm __tiQ29gt2k_menu15CalibrationItem,12,8");

extern "C" {
extern int ti_CalibrationItem[3] __asm__("__tiQ29gt2k_menu15CalibrationItem");
void *tf_CalibrationItem() __asm__("__tfQ29gt2k_menu15CalibrationItem");
void *tf_CalibrationItem() {
    if (!ti_CalibrationItem[0]) {
        rtti_tf_Item();
        __rtti_si(ti_CalibrationItem, "Q29gt2k_menu15CalibrationItem", rtti_ti_Item);
    }
    return ti_CalibrationItem;
}
}
