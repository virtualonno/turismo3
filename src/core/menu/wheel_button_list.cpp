#ifdef __GNUG__
#pragma implementation "wheel_button_list_deferred.h"
#endif
#include "gt3/compiler.h"
#include "core/camera/menu_car_camera.h"
#include "core/garage/garage_entries.h"
#include "core/garage/tuning_garage.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/car_goods_button_list.h"
#include "core/menu/garage_wheel_model.h"
#include "core/menu/item_state.h"
#include "core/menu/rtti_base_desc.h"
#include "core/race/race_entry.h"
#include "core/system/virtual_slot.h"

struct GarageEntryView;
extern const char *carEntrySetting(GarageEntryView *entry);
extern const char *wheelEntryName(const WheelEntry *wheel);
extern const char *garageCarProfileName(unsigned int entry);
extern WheelEntry *savedGarageWheelAt(unsigned int status, int index) __asm__("savedGarageWheelAt__FUii");
extern int menuControlSelectUpOrLeft(unsigned int input, unsigned long mask);
extern int menuControlSelectDownOrRight(unsigned int input, unsigned long mask);

namespace gt2k_menu {

int isWheelEquipped(int wheelIndex);

class WheelButton : public Button {
public:
    int m_wheelIndex;
    Item m_mark;
    Item *m_equippedMark;

    WheelButton(ButtonList *owner, int horizontal, float offset, PageResources *resources,
                const void *layout, const char *name, Item *mark, int index);
    virtual void onUpdate();
    virtual void onDraw();
};

} // namespace gt2k_menu

#include "wheel_button_list_deferred.h"

namespace gt2k_menu {

class WheelButtonList : public ButtonList {
public:
    Item m_mark;

    WheelButtonList(int a, int b, PageResources *resources,
                    int names, int count, const ButtonListLayout *layout,
                    int flag, int initial);
    virtual Button *createListButton(const void *layout, const char *name, float offset, int index);
    virtual int selectedIndex() const __asm__("selectedWheel__Q29gt2k_menu15WheelButtonList");
    virtual void updateEntry(void *input);
};

WheelButtonList::WheelButtonList(int a, int b, PageResources *resources,
                                 int names, int count, const ButtonListLayout *layout,
                                 int flag, int initial)
    : ButtonList(a, b, reinterpret_cast<int>(resources)),
      m_mark(0, 0) {
    float w = layout->w;
    float h = layout->h;
    float cy = layout->y + h * 0.5f;
    float cx = layout->x + w * 0.5f;
    m_posX.setPosition(cx);
    m_posY.setPosition(448.0f - cy);
    m_scaleX = w;
    m_scaleY = h;
    initButtonListItems(this, names, count, flag);
    initIndex();
    for (int i = 0; i < count; ++i) {
        if (isWheelEquipped(i)) {
            initial = i;
            break;
        }
    }
    m_index.setValue(initial);
    reinterpret_cast<ItemState *>(&m_mark)->setResourceByName("mark", resources);
}

Button *WheelButtonList::createListButton(const void *name, const char *layout, float offset, int index) {
    WheelButton *button = new WheelButton(this, m_horizontal, offset, m_resources, layout, reinterpret_cast<const char *>(name), &m_mark, index);
    button->attachTo(this);
    return button;
}

int WheelButtonList::selectedIndex() const {
    const VirtualSlot *vtable = *reinterpret_cast<const VirtualSlot *const *>(
        reinterpret_cast<const unsigned char *>(this) + 0x1c);
    const VirtualSlot &slot = vtable[9];
    WheelButton *btn = reinterpret_cast<WheelButton *(*)(const void *)>(slot.function)(
        reinterpret_cast<const char *>(this) + slot.adjust);
    return btn->m_wheelIndex;
}

void WheelButtonList::updateEntry(void *input) {
    if (size() == 0) {
        return;
    }
    ButtonList::updateEntry(input);
    GarageWheelModel *model = static_cast<GarageWheelModel *>(getSession()->currentCarBody);
    if (!model) {
        return;
    }
    unsigned int inp = reinterpret_cast<unsigned int>(input);
    if (!menuControlSelectUpOrLeft(inp, int(m_horizontal)) && !menuControlSelectDownOrRight(inp, int(m_horizontal))) {
        return;
    }
    int idx = m_index.rawValue();
    WheelEntry *wheel = savedGarageWheelAt(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()), idx);
    if (!wheel) {
        return;
    }
    const char *name = wheelEntryName(wheel);
    if (name) {
        model->setWheelName(name);
    } else {
        model->setWheelName(garageCarProfileName(reinterpret_cast<unsigned int>(getSession()->currentCar)));
    }
}

WheelButton::WheelButton(ButtonList *owner, int horizontal, float offset, PageResources *resources,
                         const void *layout, const char *name, Item *mark, int index)
    : Button(owner, horizontal, offset, resources, layout, name, 1, index),
      m_wheelIndex(index),
      m_mark(0, 0),
      m_equippedMark(mark) {
    WheelEntry *wheel = savedGarageWheelAt(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()), m_wheelIndex);
    const char *wheelName = wheelEntryName(wheel);
    if (!wheelName) {
        wheelName = "default_wheel";
    }
    reinterpret_cast<ItemState *>(&m_mark)->setResourceByName(wheelName, resources);
}

int isWheelEquipped(int wheelIndex) {
    GarageCarRecord *entry = getSession()->currentCar;
    const char *current;
    if (reinterpret_cast<const EntryCarSpec *>(entry->info)->hasOverride()) {
        current = 0;
    } else {
        current = carEntrySetting(reinterpret_cast<GarageEntryView *>(entry));
    }
    WheelEntry *wheel = savedGarageWheelAt(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()), wheelIndex);
    const char *name = (wheel->data.name[0] != 0)
        ? wheelEntryName(wheel)
        : 0;
    if (current == 0) {
        if (name == 0) {
            return 1;
        }
    } else if (name != 0) {
        return garageNamesMatch(current, name);
    }
    return 0;
}

void WheelButton::onUpdate() {
    Button::onUpdate();
    m_mark.onUpdate();
}

void WheelButton::onDraw() {
    beginDraw();
    if (!clipped()) {
        drawItem();
        float dx = m_drawX;
        float dy = m_drawY;
        if (isWheelEquipped(m_wheelIndex)) {
            m_equippedMark->m_posX.setPosition(dx);
            m_equippedMark->m_posY.setPosition(dy);
            m_equippedMark->onDraw();
        }
        drawOverlay();
        m_mark.m_posX.setPosition(dx);
        m_mark.m_posY.setPosition(dy);
        m_mark.onDraw();
    }
    endDraw();
}

} // namespace gt2k_menu
