#pragma implementation "mag_scr.h"
#include "core/menu/operator_base.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/hud/hud_texture.h"
#include "core/menu/car_goods_button_list.h"
#include "core/menu/item_state.h"
#include "core/menu/mag_scr.h"
#include "core/menu/page_manager.h"
#include "core/menu/pointer.h"
#include "core/race/r5900_math.h"
#include "core/menu/button_list_types.h"

void playMenuSe(int sound);

extern "C" {
void setUniformScale__FPff(float *display, float scale);
void setOffsetPair__FPfff(float *display, float x, float y);
void pglPushMatrix(void);
void pglPopMatrix(void);
}

namespace gt2k_menu {

void selectMapButton(Button *button, int selected) __asm__("setSelected__Q29gt2k_menu6Buttoni");

struct ButtonLink {
    ButtonLink *next, *previous;
    const int *dispatch;
};

static inline Button *buttonAt(ButtonLink *link) {
    return link ? reinterpret_cast<Button *>(reinterpret_cast<char *>(link) - sizeof(Item)) : 0;
}

struct ButtonCursor {
    ButtonLink *link;
    ButtonLink *const *list;

    ButtonCursor(ButtonLink *const *head) {
        list = head;
        link = *head;
    }
    void step() { link = link ? link->next : 0; }
    ButtonLink *take() {
        ButtonLink *current = link;
        step();
        return current;
    }
    Button *next() { return buttonAt(take()); }
};

struct MapPointer {
    Item base;
    float targetX, targetY;
    void setPosition(float x, float y) {
        base.m_posX.setPosition(x);
        base.m_posY.setPosition(y);
        targetX = x;
        targetY = y;
    }
};

struct MapInput {
    unsigned char state[200];
    int up, down, left, right;
    int shoulder[4];
    int decide;
};

struct MapButton : Button {
    MenuSpring *centerX, *centerY, *zoom;

    MapButton(ButtonList *list, PageResources *resources, const char *name, const void *layout,
              int index, MenuSpring *x, MenuSpring *y, MenuSpring *scale);
    virtual void playDecideEffect();
};

struct MapButtonList : ButtonList {
    MapPointer *pointer;
    Button *selected, *target;
    float scale, cursorX, cursorY;
    MagScrBegin *view;
    Object *viewEnd;
    MenuSpring centerX, centerY, zoom;

    MapButtonList(int names, int count, PageResources *resources, int index);
    virtual Button *createListButton(const void *layout, const char *name, float offset, int index);
    virtual void onUpdate() __asm__("updateView__Q29gt2k_menu13MapButtonList");
    virtual Button *selection() const;
    virtual void resetScroll() __asm__("placePointer__Q29gt2k_menu7MapView");
    virtual void updateEntry(void *input)
        __asm__("updateEntry__Q29gt2k_menu13MapButtonListPCQ29gt2k_menu8MapInput");
    int atCurrent() const;
    Button *findTarget(float directionX, float directionY);
    void move(float dx, float dy);
};

MapButtonList::MapButtonList(int names, int count, PageResources *resources, int index)
    : ButtonList(0, 0, (int)resources), pointer(0), selected(0), target(0), scale(1.0f),
      cursorX(320.0f), cursorY(224.0f), view(0), viewEnd(0), centerX(320.0f), centerY(224.0f), zoom(1.0f) {
    initButtonListItems(this, names, count, 0);
    initIndex();
    m_index.setValue(index);
    const void *data = resources->hiddenChild("pointer");
    void *texture = 0;
    if (data)
        texture = const_cast<ItemTextureArg *>(findPageItemResourceTexture__FUiUi(resources, data));
    pointer = reinterpret_cast<MapPointer *>(new Pointer(data, texture));
    pointer->setPosition(cursorX, cursorY);
    pointer->base.attachTo(this);
}

// Puts the pointer on the button the list currently selects.
void MapButtonList::resetScroll() {
    Button *found = 0;
    int index = 0;
    ButtonCursor cursor(reinterpret_cast<ButtonLink *const *>(static_cast<pList *>(this)));
    Button *button;
    while ((button = cursor.next()) != 0) {
        if (index == m_index.rawValue() && !*reinterpret_cast<const int *>(&m_hidesSelection)) {
            selectMapButton(button, 1);
            found = button;
        } else {
            selectMapButton(button, 0);
        }
        ++index;
    }
    if (found) {
        float x = found->m_posX.position;
        MapPointer *mark = pointer;
        cursorX = x;
        float y = found->m_posY.position;
        target = found;
        cursorY = y;
        MenuSpring &markX = mark->base.m_posX;
        MenuSpring &markY = mark->base.m_posY;
        markX.setPosition(x);
        markY.setPosition(y);
        mark->targetX = x;
        mark->targetY = y;
        centerX.position = markX.position;
        centerY.position = markY.position;
    }
}

Button *MapButtonList::createListButton(const void *layout, const char *name, float, int index) {
    MapButton *button = new MapButton(this, m_resources, name, layout, index, &centerX, &centerY, &zoom);
    button->attachTo(this);
    return button;
}

static inline void limitMaximum(MenuSpring &scale, float upper) {
    if (scale.position > upper) {
        scale.velocity = 0.0f;
        scale.position = upper;
    }
}

static inline void limitMinimum(MenuSpring &scale, float lower) {
    if (scale.position < lower) {
        scale.position = lower;
        scale.velocity = 0.0f;
    }
}

void MapButtonList::onUpdate() {
    centerX.lerp(pointer->base.m_posX.getPosition(), 0.1f);
    centerY.lerp(pointer->base.m_posY.getPosition(), 0.1f);
    if (target)
        zoom.lerp(30.0f / target->m_scaleX, 0.05f);
    limitMaximum(zoom, 2.0f);
    limitMinimum(zoom, 0.5f);
    if (view)
        view->setView(zoom.getPosition(), centerX.getPosition(), centerY.getPosition());
}

Button *MapButtonList::selection() const { return selected; }

int MapButtonList::atCurrent() const {
    float x = pointer->base.m_posX.position;
    float y = pointer->base.m_posY.position;
    float dx = cursorX - x;
    float dy = cursorY - y;
    if (dx * dx + dy * dy < 144.0f)
        return 1;
    return 0;
}

// Finds the button that lies nearest and straightest in the given direction.
Button *MapButtonList::findTarget(float directionX, float directionY) {
    float fromX = cursorX;
    float fromY = cursorY;
    Button *best = 0;
    float bestScore = 0.0f;
    ButtonCursor cursor(reinterpret_cast<ButtonLink *const *>(static_cast<pList *>(this)));
    Button *button;
    while ((button = cursor.next()) != 0) {
        float dx = button->m_posX.position - fromX;
        float dy = button->m_posY.position - fromY;
        float distance = dx * dx + dy * dy;
        if (distance <= 0.0f)
            continue;
        float inverse = 1.0f / eeSqrtfPure(distance);
        float along = directionX * (dx * inverse) + directionY * (dy * inverse);
        if (along < 0.0f)
            continue;
        float score = along * along * inverse;
        if (score > bestScore) {
            bestScore = score;
            best = button;
        }
    }
    return best;
}

void MapButtonList::move(float dx, float dy) {
    Button *next = findTarget(dx, dy);
    if (next)
        target = next;
}

void MapButtonList::updateEntry(void *state) {
    const MapInput *input = reinterpret_cast<const MapInput *>(state);
    if (target) {
        cursorX = target->m_posX.position;
        cursorY = target->m_posY.position;
        float x = cursorX, y = cursorY;
        pointer->targetX = x;
        pointer->targetY = y;
    } else {
        pointer->setPosition(320.0f, 224.0f);
    }
    if (selected != target) {
        if (selected) {
            selected->setSelected(0);
            selected = 0;
        }
        if (atCurrent()) {
            selected = target;
            selected->setSelected(1);
        }
    }
    if (input->up) {
        move(0.0f, -1.0f);
        playMenuSe(3);
    } else if (input->down) {
        move(0.0f, 1.0f);
        playMenuSe(3);
    } else if (input->left) {
        move(-1.0f, 0.0f);
        playMenuSe(3);
    } else if (input->right) {
        move(1.0f, 0.0f);
        playMenuSe(3);
    } else if (input->decide && selection()) {
        decide();
    }
}

MapButton::MapButton(ButtonList *list, PageResources *resources, const char *name, const void *layout,
                     int index, MenuSpring *x, MenuSpring *y, MenuSpring *scale)
    : Button(list, 0, 0.0f, resources, name, static_cast<const char *>(layout), 0, index),
      centerX(x), centerY(y), zoom(scale) {
}

void MapButton::playDecideEffect() {
    int done;
    float x = m_drawX, y = m_drawY;
    float width = m_scaleX, height = m_scaleY;
    DecideEffect *effect = new DecideEffect(&done, x, y, width, height);
    effect->bindView(&zoom->position, &centerX->position, &centerY->position);
    effect->attachTo(this);
    while (done != 1)
        setPageMode(1);
}

MagScrBegin::MagScrBegin() : scale(1.0f), centerX(320.0f), centerY(224.0f) {
    m_priority = -1.0f;
}

void MagScrBegin::setView(float zoom, float x, float y) {
    scale = zoom;
    centerX = x;
    centerY = y;
}

void MagScrBegin::onDraw() {
    pglMatrixMode(1);
    pglPushMatrix();
    float s = scale;
    float tx = 320.0f / s - centerX;
    float ty = 224.0f / s - centerY;
    scaleModel(s, s, 1.0f);
    translateModel(tx, ty, 0.0f);
    setUniformScale__FPff(reinterpret_cast<float *>(&hudFontDisplay), scale);
    setOffsetPair__FPfff(reinterpret_cast<float *>(&hudFontDisplay), tx, ty);
    pglMatrixMode(0);
}

MagScrEnd::MagScrEnd() {
    m_priority = 20.0f;
}

void MagScrEnd::onDraw() {
    setUniformScale__FPff(reinterpret_cast<float *>(&hudFontDisplay), 1.0f);
    setOffsetPair__FPfff(reinterpret_cast<float *>(&hudFontDisplay), 0.0f, 0.0f);
    pglMatrixMode(1);
    pglPopMatrix();
    pglMatrixMode(0);
}

} // namespace gt2k_menu
