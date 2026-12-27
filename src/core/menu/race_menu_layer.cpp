#include "core/menu/operator_base.h"
#include "core/system/unit_arena_64.h"
#include "core/hud/race_display_types.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/menu/object.h"
#include "core/menu/control_base.h"
#include "core/menu/menu_color.h"
#include "core/menu/page_resources.h"
#include "game/RaceMenuLayer.h"
#define GT3_CORE_RACE_RACE_MENU_PAGE_H
#define INCLUDE_GAME_REPLAYOPTION_H
#include "core/race/pause_menu.h"
#include "core/system/control.h"
#include "core/system/virtual_slot.h"
#include "game/RaceMenuWindow.h"
#include <new>

extern gt2k_menu::Object *createRaceGroup(RaceMenuPage *page, const char *name);
extern gt2k_menu::Item *createRaceItem(RaceMenuPage *page, gt2k_menu::Transitive *parent, const char *name, int front);
extern gt2k_menu::Item *attachRaceItem(gt2k_menu::Transitive *parent, gt2k_menu::Item *item, int front);
extern void beginRaceMenu(Surface *surface);
extern void endRaceMenu();
void playMenuSe(int soundId);
void updateSelection(RaceMenuSelectWindow *) __asm__("updateSelection__16RaceSelectWindow");

extern "C" void resetTransitiveScript(gt2k_menu::Transitive *obj);
extern "C" void visit__Q29gt2k_menu6ObjectPFvPQ29gt2k_menu6ObjectPvT2T2_vPvT2T2(
    gt2k_menu::Object *node,
    void (*fn)(gt2k_menu::Object *, void *, void *, void *),
    void *arg1, void *arg2, void *arg3);
extern "C" void load__21RaceMenuLayerLoadViewP12RaceMenuPagePCc(RaceMenuLayer *, RaceMenuPage *, const char *);

struct RaceMenuLayerLoadView {
    gt2k_menu::Object *group;
    gt2k_menu::Object root;

    void load(RaceMenuPage *page, const char *name);
};

struct RaceSelectItem {
    int selected;
    int pad4;
    int pad8;
    int enabled;
    const VirtualSlot *vtable;

    void onUpdate() {
        const VirtualSlot &slot = vtable[1];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    void onSelect() {
        const VirtualSlot &slot = vtable[2];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct RaceSelectWindow {
    RaceMenuWindow base;
    RaceSelectItem **items;
    int count;
    int selected;
    int decided;
    int canceled;
    int anyInput;
    int seEnabled;

    void updateSelection();
};

RaceMenuLayer::~RaceMenuLayer() {
    clearLayer();
    resetLayer();
}

void RaceMenuLayerLoadView::load(RaceMenuPage *page, const char *name) {
    group = createRaceGroup(page, name);
    group->attachTo(&root);
}

gt2k_menu::Item *RaceMenuLayer::createItem(RaceMenuPage *page, const char *name, int front) {
    if (layer)
        return createRaceItem(page, layer, name, front);
    return 0;
}

gt2k_menu::Item *RaceMenuLayer::attachItem(gt2k_menu::Item *item, int front) {
    if (layer)
        return attachRaceItem(layer, item, front);
    return item;
}

void RaceMenuLayer::removeItem(gt2k_menu::Transitive *item) {
    if (item)
        item->onScript(0);
}

void RaceMenuLayer::setVisible(gt2k_menu::Transitive *item, bool visible) {
    if (item)
        item->m_visible = visible;
}

void RaceMenuLayer::drawLayer(int sorted) {
    if (layer && enabled) {
        if (sorted) {
            root.onDraw();
        } else {
            root.drawTree();
        }
    }
}

void RaceMenuLayer::renderLayer(Surface *surface, int sorted) {
    if (layer && enabled) {
        beginRaceMenu(surface);
        if (sorted) {
            root.onDraw();
        } else {
            root.drawTree();
        }
        endRaceMenu();
    }
}

void RaceMenuLayer::updateLayer() {
    root.onUpdate();
}

void RaceMenuLayer::resetLayer() {
    root.clear();
    root.onUpdate();
}

void RaceMenuLayer::clearLayer() {
    if (layer) {
        layer->markDead();
        layer = 0;
    }
    root.onUpdate();
}

void RaceMenuLayer::broadcastEvent(void *msg) {
    if (layer) {
        layer->broadcastEvent(msg);
    }
}

void resetLayerItemCb(gt2k_menu::Object *obj, void *, void *, void *) {
    gt2k_menu::Transitive *t = dynamic_cast<gt2k_menu::Transitive *>(obj);
    if (t) {
        resetTransitiveScript(t);
    }
}

void resetLayerItems(RaceMenuLayer *layer) {
    if (layer->layer) {
        visit__Q29gt2k_menu6ObjectPFvPQ29gt2k_menu6ObjectPvT2T2_vPvT2T2(
            layer->layer, resetLayerItemCb, 0, 0, 0);
    }
}

void RaceMenuWindow::loadWindow(RaceMenuPage *page, const char *name, const char *anchorName) {
    load__21RaceMenuLayerLoadViewP12RaceMenuPagePCc(this, page, name);
    if (anchorName)
        loadAnchor(page, anchorName);
}

void RaceMenuWindow::loadAnchor(RaceMenuPage *page, const char *name) {
    anchor = createItem(page, name, 1);
}

void RaceMenuWindow::setAnchor(gt2k_menu::Transitive *item) {
    anchor = item;
}

float RaceMenuWindow::width() const {
    if (!anchor || !layer)
        return -1.0f;
    return anchor->m_scaleX;
}

float RaceMenuWindow::height() const {
    if (!anchor || !layer)
        return -1.0f;
    return anchor->m_scaleY;
}

float RaceMenuWindow::x() const {
    if (!anchor || !layer)
        return -1.0f;
    return anchor->m_posX.position + layer->m_posX.position;
}

float RaceMenuWindow::y() const {
    if (!anchor || !layer)
        return -1.0f;
    return anchor->m_posY.position + layer->m_posY.position;
}

void RaceMenuWindow::setX(float position) {
    if (anchor && layer)
        layer->m_posX.setPosition(position - anchor->m_posX.position);
}

void RaceMenuWindow::setY(float position) {
    if (anchor && layer)
        layer->m_posY.setPosition(position - anchor->m_posY.position);
}

void RaceMenuSelectWindow::update(Control *control) {
    updateLayer();
    unsigned confirm = control->pressed() & 0x40;
    confirmed = confirm != 0;
    cancelled = !confirmed && (control->pressed() & 0x80);
    int moved = 0;
    int up = control->repeat(1, 30, 3);
    int down = control->repeat(2, 30, 3);
    int left = control->repeat(4, 30, 3);
    int right = control->repeat(8, 30, 3);
    int prev = (up != 0) | (left != 0);
    int next = (down != 0) | (right != 0);
    anyInput = (confirmed != 0) | (cancelled != 0) | prev | next;
    int old = cursor;
    if (playsSounds) {
        if (confirmed)
            playMenuSe(7);
        else if (cancelled)
            playMenuSe(1);
    }
    if (cursor > 0 && prev) {
        --cursor;
        moved = 1;
    } else if (cursor < activeCount - 1 && next) {
        ++cursor;
        if (!activeList[cursor]->enabled)
            --cursor;
        else
            moved = 1;
    }
    if (moved) {
        activeList[old]->active = false;
        activeList[old]->apply();
        activeList[cursor]->active = true;
        activeList[cursor]->apply();
        playMenuSe(3);
    }
    updateSelection(this);
}

void RaceSelectWindow::updateSelection() {
    for (int i = 0; i < count; ++i) {
        RaceSelectItem *item = items[i];
        int sel = (selected == i);
        if (item->selected != sel) {
            item->selected = sel;
            item->onSelect();
        }
        items[i]->onUpdate();
    }
}

int RaceMenuLayer::isEnabled() const {
    return enabled;
}

void RaceMenuLayer::setEnabled(int value) {
    enabled = value;
}

gt2k_menu::Transitive *RaceMenuLayer::getLayer() { return layer; }
const gt2k_menu::Transitive *RaceMenuLayer::getLayer() const { return layer; }

RaceMenuLayer::RaceMenuLayer() : layer(0), enabled(1) {
}
