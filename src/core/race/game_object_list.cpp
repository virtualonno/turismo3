#include "ee_hw.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/race/game_object.h"

extern "C" int disableInterrupts();

GameObjectController *GameObjectList::defaultController = 0;

GameObjectList::GameObjectList(GameObject *target, GameObjectController *owner) {
    object = target;
    controller = owner ? owner : defaultController;
    linked = 0;
    priority = 0;
    previous = 0;
    next = 0;
}

GameObjectList::~GameObjectList() {
    unlink();
}

void GameObjectList::update() {
    if (object) {
        object->update();
    }
}

void GameObjectList::draw(RenderContext *context) {
    if (object) {
        object->draw(context);
    }
}

void GameObjectList::link() {
    if (linked) {
        return;
    }
    GameObjectController *ctrl = controller;
    if (!ctrl) {
        return;
    }
    int enabled = disableInterrupts();
    GameObjectList *prev = 0;
    GameObjectList *curr = ctrl->first;
    while (curr && priority < curr->priority) {
        prev = curr;
        curr = curr->next;
    }
    if (!prev) {
        ctrl->first = this;
    } else {
        prev->next = this;
    }
    if (curr) {
        curr->previous = this;
    }
    previous = prev;
    next = curr;
    linked = 1;
    if (enabled) {
        ee_ei();
    }
}

void GameObjectList::unlink() {
    if (!linked) {
        return;
    }
    GameObjectController *ctrl = controller;
    if (!ctrl) {
        return;
    }
    int enabled = disableInterrupts();
    GameObjectList *prev = previous;
    GameObjectList *nxt = next;
    if (!prev) {
        ctrl->first = nxt;
    } else {
        prev->next = nxt;
    }
    if (nxt) {
        nxt->previous = prev;
    }
    linked = 0;
    if (enabled) {
        ee_ei();
    }
}

void GameObjectList::setPriority(int pri) {
    int enabled = disableInterrupts();
    int wasLinked = linked;
    unlink();
    priority = pri;
    if (wasLinked) {
        link();
    }
    if (enabled) {
        ee_ei();
    }
}

GameObjectController::GameObjectController() : GameObjectList(0, 0), first(0) {}

GameObjectController::~GameObjectController() {
    for (GameObjectList *item = first; item; item = item->next) {
        item->unlink();
        item->controller = 0;
    }
}

void GameObjectController::update() {
    for (GameObjectList *item = first; item; item = item->next) {
        item->update();
    }
}

void GameObjectController::draw(RenderContext *context) {
    for (GameObjectList *item = first; item; item = item->next) {
        item->draw(context);
    }
}

GameObjectList *GameObjectController::getFirst() const {
    return first;
}

void GameObjectController::setFirst(GameObjectList *list) {
    first = list;
}
