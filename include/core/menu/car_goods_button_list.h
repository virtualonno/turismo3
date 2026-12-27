#ifndef GT3_CORE_MENU_CAR_GOODS_BUTTON_LIST_H
#define GT3_CORE_MENU_CAR_GOODS_BUTTON_LIST_H

#include "gt3/edition.h"

#include "core/menu/button_entry.h"
#ifndef GT3_TRANSITIVE_OWNER
#include "core/menu/button_list_base.h"
#endif
#include "core/menu/object.h"
#include "core/menu/plist.h"
#include "core/garage/game_status_view.h"
#include "core/menu/smart_index.h"

extern "C" unsigned long carDatabaseKey(const char *name);
const char *garageCarCellName(unsigned int key);
int garageNamesMatch(const char *a, const char *b);

namespace gt2k_menu {

#if GT3_REGION_HIDDEN_CARS
int isCarHiddenByRegion(unsigned long key) __asm__("isCarHiddenByRegion__9gt2k_menui");
#endif
void initButtonListItems(void *self, int names, int count, int flag);

struct ButtonListLayout;
struct SliderSpec;
struct MultiButtonSpec;

class PageResources;

struct ButtonListOwner {
    unsigned char ownerState[0x104];
    int m_count;
    const char **m_names;
};

struct ButtonListLayout {
    unsigned char pad_0x00[0x44];
    float x;
    float y;
    unsigned char pad_0x4c[0x50 - 0x4c];
    float w;
    float h;
    unsigned char pad_0x58[0x6c - 0x58];
};

class ButtonList;

enum MenuFlag { FlagOff, FlagOn };

class Button : public Item, public Cell<Button> {
public:
    MenuFlag m_horizontal;
    PageResources *m_resources;
    ButtonList *m_owner;
    const void *m_data;
    const char *m_name;
    Item *m_focusItem;
    float m_offset;
    float m_baseY;
    int m_index;
    MenuFlag m_selected;
    MenuFlag m_scrollable;
    MenuFlag m_activeState;
    MenuFlag m_pendingFade;
    int (*m_enableTest)(void *, int);
    void *m_enableContext;
    float m_fade;
    MenuFlag m_layoutReady;
    float m_savedPosX;
    float m_savedPosY;
    float m_drawX;
    float m_drawY;

    Button(const void *data, const void *res);
    Button(ButtonList *owner, int horizontal, float offset, PageResources *resources,
           const void *layout, const char *name, int scrollable, int index);
    virtual ~Button();
    virtual void onUpdate();
    virtual void onDraw();
    virtual void onButtonSlot9() __asm__("carGoodsButtonSlot9Noop");
    virtual void setVisible(int visible) __asm__("setCarGoodsVisible__FUiUi");
    virtual void bind(void *owner, void *arg) __asm__("menuButtonBind");
    /* Returns whether the list may still move its selection with this input. */
    virtual int onPad(void *pad) __asm__("onCarGoodsPad__Fv");
    virtual void decide() __asm__("menuButtonCancel");
    virtual void onSelect() __asm__("menuButtonOnLeave");
    virtual void onDeselect() __asm__("menuButtonActivate");
    virtual void playDecideEffect() __asm__("playButtonDecideEffect__9gt2k_menuPQ29gt2k_menu6Button");
    virtual void playBlinkEffect() __asm__("playButtonBlinkEffect__FP21GarageButtonAnimation");
    virtual void playFadeEffect() __asm__("playButtonFadeEffect__FP21GarageButtonAnimation");
    const char *name() const;
    int isEnabled() const;
    void positionInList();
    void setSelected(int selected);
    void beginDraw();
    void drawItem();
    void drawOverlay();
    void endDraw();
    int clipped() const;
};

#if defined(GT3_TRANSITIVE_OWNER)
#define GT3_BUTTON_LIST_BASE public Drawable, public List<Button>
#else
#define GT3_BUTTON_LIST_BASE public ButtonListBase, public List<Button>
#endif
class ButtonList : GT3_BUTTON_LIST_BASE {
public:
    MenuFlag m_horizontal;
    MenuFlag m_wrap;
    PageResources *m_resources;
    Transitive *m_focusGroup;
    Transitive *m_disableGroup;
    SmartIndexT<int> m_index;
    bool m_hidesSelection;
    bool m_animatesSelection;
    Button *m_lastCreatedButton;
    float m_spacing;
    bool m_scrollable;
    MenuSpring m_scrollX;
    MenuSpring m_scrollY;
    float m_scrollDist;
    void *m_bindArg;
    void *m_bindTarget;
    Item *m_focusItem;
    Item *m_disableItem;

    ButtonList(int a, int b, int c);
    ButtonList(int a, int b, int c,
               float x, float y, float width, float height,
               const char **names, int count, float spacing,
               bool scrollable, int start, int flags);
    virtual ~ButtonList();
    virtual void onUpdate();
    virtual void onDraw() __asm__("onDraw__Q29gt2k_menu8Drawable");
    virtual Button *createListButton(const void *layout, const char *name, float offset, int index);
    virtual void populateItems(const char **names, int count, int start)
        __asm__("initButtonListItems__9gt2k_menuPviii");
    virtual float scrollOffsetForCenter();
    virtual Button *selection() const __asm__("currentButton__Q29gt2k_menu10ButtonList");
    virtual void resetScroll();
    virtual int selectedIndex() const __asm__("buttonListVirtualHead__FUi");
    virtual void decide() __asm__("updateLevelBase__9gt2k_menuPv");
    virtual void updateEntry(void *input) __asm__("updateEntryBase");

    void initIndex();
#ifndef GT3_TRANSITIVE_OWNER
    int currentIndex() const { return m_index.rawValue(); }
    int isHorizontal() const { return m_horizontal; }
    bool hidesSelection() const { return m_hidesSelection == true; }
#endif
    void bind(void *owner, void *arg);
    void setItemsHidden(int hidden);
    void showSelection() __asm__("deactivate__Q29gt2k_menu10ButtonList");
    void hideSelection() __asm__("activate__Q29gt2k_menu10ButtonList");
    void selectByName(const char *name);
    void selectIndexAndRefresh(int value);
    void selectAtOffset(float position);
    float centerScrollOffset();
    const void *selectedPage();
    int stepPrevScrolling();
    int stepNextScrolling();
    Button *current();
    float extent() const;
    float contentExtent();
    void initDecorations();
    void sortEntries(int (*compare)(const void *, const void *)) __asm__("sortButtonList");
    void refresh();
    float scrollDelta();
    float totalWidth();
    float totalHeight();
    float widthBeforeSelected();
    float widthFromSelected();
    float heightBeforeSelected();
    float heightFromSelected();
    void setFocusGroup(Object *parent, const char *name);
    void setDisableGroup(Object *parent, const char *name);
    Button *createSliderItem(const void *layout, const ButtonEntry *entry, float offset, int index);
    Button *createMultiItem(const void *layout, const ButtonEntry *entry, float offset, int index);
    Button *createFreeItem(const void *layout, const ButtonEntry *entry, float offset, int index);
    Button *createConcurrentItem(const void *layout, const ButtonEntry *entry, float offset, int index);
};
#undef GT3_BUTTON_LIST_BASE

class CarGoodsButtonList : public ButtonList {
public:
    CarGoodsButtonList(int a, int b, int c,
                       const char **names, int count,
                       float cx, float cy, float w, float h,
                       int, int start, int flag)
        : ButtonList(a, b, c) {
        m_posX.setPosition(cx);
        m_posY.setPosition(cy);
        m_scaleX = w;
        m_scaleY = h;
        populateItems(names, count, flag);
        initIndex();
        unsigned char *status = reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x307c8;
        const char *current = garageCarCellName(*reinterpret_cast<unsigned int *>(status + 0x538));
        if (current != 0) {
            int skipped = 0;
            int i;
            for (i = 0; i < count; i++) {
#if GT3_REGION_HIDDEN_CARS
                if (isCarHiddenByRegion(carDatabaseKey(names[i]))) {
                    skipped++;
                    continue;
                }
#endif
                if (garageNamesMatch(names[i], current)) {
                    break;
                }
            }
            if (i < count) {
                m_index.setValue(i - skipped);
            } else {
                m_index.setValue(start);
            }
        } else {
            m_index.setValue(start);
        }
    }
    virtual void populateItems(const char **names, int count, int start);
};

class DealerButtonList : public ButtonList {
public:
    DealerButtonList(int a, int b, int c,
                     float cx, float cy, float w, float h,
                     const char **names, int count,
                     int, int start, const ButtonListLayout *altLayouts)
        : ButtonList(a, b, c) {
        m_posX.setPosition(cx);
        m_posY.setPosition(cy);
        m_scaleX = w;
        m_scaleY = h;
        populateItems(names, count, reinterpret_cast<int>(altLayouts));
        initIndex();
        m_index.setValue(start);
    }
    virtual void populateItems(const char **names, int count, int start);
};

struct TopButton : public Button {
    TopButton(ButtonList *owner, int horizontal, float offset,
              PageResources *resources, const void *layout,
              const char *name, int scrollable, int index);
    virtual void onDraw() __asm__("drawTopButton__9gt2k_menuPQ29gt2k_menu6Button");
};

class TopButtonList : public ButtonList {
public:
    TopButtonList(int a, int b, int c,
                  const char **names, int count,
                  float cx, float cy, float w, float h,
                  int flag, int start);
    virtual Button *createListButton(const void *layout, const char *name, float offset, int index);
    virtual float scrollOffsetForCenter() __asm__("scrollDelta__Q29gt2k_menu13TopButtonList");
};

} // namespace gt2k_menu

#endif
