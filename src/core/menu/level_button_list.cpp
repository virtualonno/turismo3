#include "core/menu/button_list_cfg.h"
#include "core/menu/item_state.h"
#include "core/menu/object.h"
#include "core/menu/page_movies.h"
#include "core/menu/plist.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"

extern "C" {
void updateEntryBase(...);
void updateLevelBase__9gt2k_menuPv(void *self);
void initButtonListItems__9gt2k_menuPviii(void *self, int a, int b, int c);
void initIndex__Q29gt2k_menu10ButtonList(void *self);
void setValue__Q29gt2k_menut11SmartIndexT1Zii(void *self, int value);
}

namespace gt2k_menu {

struct LevelPanels {
#if !GT3_DUAL_MPEG_RPC
    unsigned char menuState[14864];
#else
    unsigned char menuState[14896];
#endif
    int savedLevel;
};

struct PageResources;

struct LevelItemInput {
    unsigned char inputState[0xc0];
    const VirtualSlot *vtable;
    int readButtons() {
        const VirtualSlot &slot = vtable[5];
        return reinterpret_cast<int (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct LevelItemState : ItemState {
    unsigned char buttonState[0x20];
    ItemState *child;
};

struct LevelButtonItem {
    unsigned char drawableState[0xb0];
    pList items;
    unsigned char layoutFlags[0xc4 - 0xb0 - sizeof(pList)];
    const PageResources *resources;
    unsigned char listState[0x12c - 0xc8];
    int proMode;

    void updateLevel(LevelItemInput *input);
};

struct ButtonListBase : public Object {
    unsigned char listData[0xb0 - 0x20];
    virtual ~ButtonListBase();
};

struct ButtonList : public ButtonListBase, public pList {
    unsigned char layoutFlags[0xc4 - 0xbc];
    const PageResources *resources;
    unsigned char scrollState[0xd0 - 0xc8];
    unsigned char smartIndex[0xf8 - 0xd0];
    int entryMode;
    unsigned char listTail[0x128 - 0xfc];

    ButtonList(int a, int b, int c);
    virtual ~ButtonList();
    virtual void onUpdate();
    virtual void onDraw() __asm__("onDraw__Q29gt2k_menu8Drawable");
    virtual void *createListButton(const void *, const char *, float, int)
        __asm__("createListButton__Q29gt2k_menu10ButtonListPCvPCcfi");
    virtual void populateItems(const char **, int, int)
        __asm__("initButtonListItems__9gt2k_menuPviii");
    virtual float scrollOffsetForCenter()
        __asm__("scrollOffsetForCenter__Q29gt2k_menu10ButtonList");
    virtual void *selection() const
        __asm__("currentButton__Q29gt2k_menu10ButtonList");
    virtual void resetScroll()
        __asm__("resetScroll__Q29gt2k_menu10ButtonList");
    virtual int selectedIndex() const
        __asm__("buttonListVirtualHead__FUi");
    virtual void decide()
        __asm__("updateLevelBase__9gt2k_menuPv");
    virtual void updateEntry(void *input)
        __asm__("updateEntryBase");
};

static inline int hasButton(LevelItemInput *input, int mask) {
    return (input->readButtons() & mask) != 0;
}

struct LevelButtonList : public ButtonList {
    LevelPanels *panels;
    int flag;

    LevelButtonList(LevelPanels *panelsIn, int a, int b, int c, int argA, int argB, int savedLevel)
        : ButtonList(a, b, c) {
        entryMode = 0;
        panels = panelsIn;
        flag = 1;
        initButtonListItems__9gt2k_menuPviii(this, argA, argB, 0);
        initIndex__Q29gt2k_menu10ButtonList(this);
        int clamped = savedLevel;
        if (clamped >= 3) {
            clamped = 2;
        }
        setValue__Q29gt2k_menut11SmartIndexT1Zii(smartIndex, clamped);
    }
    virtual void decide() __asm__("syncSelectedLevel__Q29gt2k_menu17GoodiesButtonList");
    virtual void updateEntry(void *inputArg)
        __asm__("updateLevel__Q29gt2k_menu15LevelButtonItemPQ29gt2k_menu14LevelItemInput");
};

static char kLevelProStorage[8] __asm__("kLevelProStorage.level_button_list") __attribute__((aligned(8), section(".sdata"))) = "pro";
extern const char kLevelProName[] __asm__("kLevelProStorage.level_button_list");
static char kLevelProAStorage[8] __asm__("kLevelProAStorage.level_button_list") __attribute__((aligned(8), section(".sdata"))) = "pro_a";
extern const char kLevelProAName[] __asm__("kLevelProAStorage.level_button_list");
static char kLevelHardStorage[8] __asm__("kLevelHardStorage.level_button_list") __attribute__((aligned(8), section(".sdata"))) = "hard";
extern const char kLevelHardName[] __asm__("kLevelHardStorage.level_button_list");
static char kLevelHardAStorage[8] __asm__("kLevelHardAStorage.level_button_list") __attribute__((aligned(8), section(".sdata"))) = "hard_a";
extern const char kLevelHardAName[] __asm__("kLevelHardAStorage.level_button_list");

inline void LevelButtonList::updateEntry(void *inputArg) {
    LevelButtonItem *itemView = reinterpret_cast<LevelButtonItem *>(this);
    LevelItemInput *input = reinterpret_cast<LevelItemInput *>(inputArg);
    pCell *cell = itemView->items.at(2);
    LevelItemState *item = cell ? reinterpret_cast<LevelItemState *>(reinterpret_cast<unsigned char *>(cell) - 0x100) : 0;
    if (item != 0) {
        if (hasButton(input, 0x2000) && hasButton(input, 0x10000)) {
            if (itemView->proMode == 0) {
                item->setResourceByName(kLevelProName, itemView->resources);
                if (item->child != 0) {
                    item->child->setResourceByName(kLevelProAName, itemView->resources);
                }
                itemView->proMode = 1;
            }
        } else {
            if (itemView->proMode != 0) {
                item->setResourceByName(kLevelHardName, itemView->resources);
                if (item->child != 0) {
                    item->child->setResourceByName(kLevelHardAName, itemView->resources);
                }
                itemView->proMode = 0;
            }
        }
    }
    updateEntryBase(itemView, input);
}

inline void LevelButtonList::decide() {
    updateLevelBase__9gt2k_menuPv(this);
    int level = *reinterpret_cast<int *>(smartIndex);
    if (level == 2 && flag != 0) {
        level = 3;
    }
    panels->savedLevel = level;
}

struct GoodiesButtonList : public ButtonList {
    GoodiesButtonList(int a, int b, int c, int argA, int argB)
        : ButtonList(a, b, c) {
        entryMode = 0;
        initButtonListItems__9gt2k_menuPviii(this, argA, argB, 0);
        initIndex__Q29gt2k_menu10ButtonList(this);
    }
    virtual void updateEntry(void *) __asm__("invokeUpdateEntryBase__9gt2k_menuv");
};

inline void GoodiesButtonList::updateEntry(void *) {
    updateEntryBase();
}

LevelButtonList *createGoodiesButtonList(LevelPanels *panels, ButtonListCfg *cfg, void *, void *, int a, int b, int c)
    __asm__("createGoodiesButtonList__9gt2k_menuPQ29gt2k_menu11LevelPanelsPQ29gt2k_menu13ButtonListCfgPvT3iii");
GoodiesButtonList *createLevelButtonList(void *, ButtonListCfg *cfg, void *, void *, int a, int b, int c)
    __asm__("createLevelButtonList__9gt2k_menuPvPQ29gt2k_menu13ButtonListCfgT1T1iii");

} // namespace gt2k_menu

MenuEntry_8 arcadeButtonFactories[2] = {
    MenuEntry_8("menu_goodies", (void *)gt2k_menu::createLevelButtonList),
    MenuEntry_8("menu_level", (void *)gt2k_menu::createGoodiesButtonList),
};

namespace gt2k_menu {

extern const int arcadePageCallbackCount = 2;

LevelButtonList *createGoodiesButtonList(LevelPanels *panels, ButtonListCfg *cfg, void *, void *, int a, int b, int c) {
    int savedLevel = panels->savedLevel;
    LevelButtonList *list = new LevelButtonList(panels, a, b, c, cfg->argA, cfg->argB, savedLevel);
    return list;
}

GoodiesButtonList *createLevelButtonList(void *, ButtonListCfg *cfg, void *, void *, int a, int b, int c) {
    GoodiesButtonList *list = new GoodiesButtonList(a, b, c, cfg->argA, cfg->argB);
    return list;
}

} // namespace gt2k_menu
