#include "gt3/edition.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#if GT3_REGION_HIDDEN_CARS
#include "core/garage/reguration_result.h"
#endif
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_cfg.h"
#include "core/menu/car_goods_button.h"
#include "core/menu/car_goods_button_list.h"
#include "core/menu/free_agent.h"
#include "core/menu/game_status_owner.h"
#include "core/menu/garage_button_list.h"
#include "core/menu/garage_panel_entries.h"
#include "core/menu/gtmode_control.h"
#include "core/menu/labeled_button_list.h"
#include "core/menu/object.h"
#include "core/menu/page_callback.h"
#include "core/menu/page_resources.h"
#include "core/menu/plist.h"
#include "core/menu/records_menu_arg.h"
#include "core/race/race_database.h"
#include "core/race/race_entry.h"
#include "core/system/pdistd_print_format.h"
#include "gt3/edition.h"
#include <string.h>

extern void *findPageChildItem(unsigned int a);
extern gt2k_menu::pList *savedGarageCarList(unsigned int garage);
extern unsigned int savedGarageSelectedCar(unsigned int status);

struct WheelEntry;
extern const char *wheelEntryName(const WheelEntry *wheel);
extern int savedGarageWheelCount(unsigned int garage);
extern gt2k_menu::pList *savedGarageWheelList(unsigned int garage);
extern int languageInfo;

int raceCarCount(const RaceDatabaseView *db);
void formatRacePrizeCar(const RaceDatabaseView *db, char *out, int index);
int garageNamesMatch(const char *a, const char *b);

namespace gt2k_menu {

struct GaragePanelOwner {
    GtmodeControl base;
};

struct GaragePanelParent {
    unsigned char pad000[0x108];
    const int *m_ids;
};

struct RectLayout {
    unsigned char pad00[0x44];
    float x;
    float y;
    unsigned char pad4c[0x50 - 0x4c];
    float w;
    float h;
};

struct MapButtonList;

struct MapButtonListStorage {
    Object base;
    char layout[364 - sizeof(Object)];
    static void *operator new(size_t size) { return Object::operator new(size); }
    static void operator delete(void *ptr) { Object::operator delete(ptr); }
    MapButtonListStorage(int argA, int argB, PageResources *resources, int start)
        __asm__("__Q29gt2k_menu13MapButtonListiiPQ29gt2k_menu13PageResourcesi");
};

class WheelButtonList : public ButtonList {
public:
    Item m_mark;

    WheelButtonList(int a, int b, PageResources *resources,
                    int names, int count, const ButtonListLayout *layout,
                    int flag, int initial);
    virtual ~WheelButtonList();
    virtual Button *createListButton(const void *layout, const char *name, float offset, int index);
    virtual int selectedIndex() const __asm__("selectedWheel__Q29gt2k_menu15WheelButtonList");
    virtual void updateEntry(void *input);
};

struct GaragePanelListIter {
    pCell *m_cur;
    pList *m_list;

    GaragePanelListIter(pList *list) : m_cur(list->headLink()), m_list(list) {}
    pCell *next() {
        pCell *cur = m_cur;
        m_cur = cur ? cur->nextLink() : 0;
        return cur;
    }
};

GarageButtonList *createGaragePanel(GaragePanelOwner *owner, GaragePanelParent *parent, int a, int unused3, int b, int c, int d, int e);
GarageButtonList *createGarageTradePanel(GaragePanelOwner *owner, GaragePanelParent *parent, int a, int unused3, int b, int c, int d, int e);
WheelButtonList *createWheelButtonList(void *, GaragePanelParent *parent, const ButtonListLayout *layout, void *, int a, int b, PageResources *resources, int initial);
CarGoodsButton *createCarGoodsButton(void *, ButtonListCfg *cfg, RectLayout *rect, void *, int a, int b, int c, int d);
ButtonList *createRegulatedCarList(void *, ButtonLabelSource *owner, const ButtonListLayout *layout, Object *parent, int horizontal, int wrap, int resources, int start);
MapButtonList *createMapMenuButtons(void *, ButtonListCfg *cfg, RectLayout *, void *, int, int, int mode, int start);
CarGoodsButtonList *createCarGoodsButtonList(void *, ButtonListOwner *owner, const ButtonListLayout *rect, void *, int a, int b, int c, int start);
DealerButtonList *createDealerButtonList(void *, ButtonListOwner *owner, const ButtonListLayout *rect, void *, int a, int b, int c, int start);
TopButtonList *createTopButtonList(void *, ButtonListOwner *owner, const ButtonListLayout *rect, void *, int a, int b, int c, int start);
ButtonList *createButtonList(void *, ButtonListOwner *owner, const ButtonListLayout *rect, void *, int a, int b, int c, int start);

extern PageCallback gtmodePageCallbacks[];

PageCallback gtmodePageCallbacks[] = {
    GT3_DEALER_PAGE_CALLBACK(
        PageCallback("menu_car_goods", createCarGoodsButtonList),
        PageCallback("menu_dealer", createDealerButtonList)),
    PageCallback("menu_garage", createGaragePanel),
    PageCallback("menu_garage_trade", createGarageTradePanel),
    PageCallback("menu_map", createMapMenuButtons),
    PageCallback("menu_regulated_car", createRegulatedCarList),
    PageCallback("menu_ride_sure", createButtonList),
    PageCallback("menu_top", createTopButtonList),
    PageCallback("menu_wheel", createWheelButtonList),
    PageCallback("menu_wheel_shop", createCarGoodsButton),
};

GarageButtonList *createGaragePanel(GaragePanelOwner *owner, GaragePanelParent *parent, int a, int unused3, int b, int c, int d, int e) {
    unsigned int status = reinterpret_cast<unsigned int>(gt2k_game::getGameStatus());
    void *def = findPageChildItem(d);
    if (def == 0) {
        return 0;
    }
    pList *list = savedGarageCarList(status);
    int count = list->size();
    GaragePanelEntries entries(count);
    GaragePanelListIter it(list);
    int id = *parent->m_ids;
    for (int i = 0; i < count; ++i) {
        pCell *cur = it.next();
        const EntryCarSpec *spec = reinterpret_cast<const EntryCarSpec *>(reinterpret_cast<const char *>(cur) + 0x10);
        char buf[128];
        pdistd::sprintf(buf, "%s %s", spec->modelId(), spec->specLabel());
        entries.setEntry(i, id, def, buf);
    }
    int fieldE54 = static_cast<int>(gtmodeSortMode(owner->base));
    int *extra = reinterpret_cast<int *>(&owner->base.m_sortCaption);
    GarageButtonList *panel = new GarageButtonList(
        reinterpret_cast<void *>(status), "hm/hm_gr_panel", b, c, reinterpret_cast<PageResources *>(d),
        static_cast<const char **>(entries.field00()), count, reinterpret_cast<const ButtonListLayout *>(a),
        reinterpret_cast<int>(entries.field08()), e, fieldE54, extra);
    FreeAgent *agent = new FreeAgent(entries.image());
    agent->attachTo(panel);
    return panel;
}

GarageButtonList *createGarageTradePanel(GaragePanelOwner *owner, GaragePanelParent *parent, int a, int unused3, int b, int c, int d, int e) {
    unsigned int status = reinterpret_cast<unsigned int>(gt2k_game::getGameStatusOwner()->get());
    void *def = findPageChildItem(d);
    if (def == 0) {
        return 0;
    }
    pList *list = savedGarageCarList(status);
    int count = list->size();
    GaragePanelEntries entries(count);
    GaragePanelListIter it(list);
    int id = *parent->m_ids;
    for (int i = 0; i < count; ++i) {
        pCell *cur = it.next();
        const EntryCarSpec *spec = reinterpret_cast<const EntryCarSpec *>(reinterpret_cast<const char *>(cur) + 0x10);
        entries.setEntry(i, id, def, spec->modelId());
    }
    int fieldE54 = static_cast<int>(gtmodeSortMode(owner->base));
    int *extra = reinterpret_cast<int *>(&owner->base.m_sortCaption);
    GarageButtonList *panel = new GarageButtonList(
        reinterpret_cast<void *>(status), "hm/hm_gr_panel", b, c, reinterpret_cast<PageResources *>(d),
        static_cast<const char **>(entries.field00()), count, reinterpret_cast<const ButtonListLayout *>(a),
        reinterpret_cast<int>(entries.field08()), e, fieldE54, extra);
    FreeAgent *agent = new FreeAgent(entries.image());
    agent->attachTo(panel);
    return panel;
}

WheelButtonList *createWheelButtonList(void *, GaragePanelParent *parent, const ButtonListLayout *layout,
                                       void *, int a, int b, PageResources *resources, int initial) {
    void *def = findPageChildItem(reinterpret_cast<unsigned int>(resources));
    if (!def) return 0;
    int count = savedGarageWheelCount(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    GaragePanelEntries entries(count);
    int id = *parent->m_ids;
    GaragePanelListIter it(savedGarageWheelList(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus())));
    for (int i = 0; i < count; ++i) {
        pCell *entry = it.next();
        const char *name = wheelEntryName(reinterpret_cast<const WheelEntry *>(entry));
        entries.setEntry(i, id, def, name ? name : "default");
    }
    WheelButtonList *list = new WheelButtonList(a, b, resources, reinterpret_cast<int>(entries.field00()),
                                                 count, layout, reinterpret_cast<int>(entries.field08()), initial);
    FreeAgent *agent = new FreeAgent(entries.image());
    agent->attachTo(list);
    return list;
}

CarGoodsButton *createCarGoodsButton(void *, ButtonListCfg *cfg, RectLayout *rect, void *, int a, int b, int c, int d) {
    float w = rect->w;
    float h = rect->h;
    float cx = rect->x + w * 0.5f;
    float cy = 448.0f - (rect->y + h * 0.5f);
    CarGoodsButton *button = new CarGoodsButton(a, b, c, cx, cy, w, h, cfg->argA, cfg->argB, 1, d);
    return button;
}

static inline const char *selectedRaceCode() {
    return reinterpret_cast<const char *>(gt2k_game::getGameStatus()) + 0x3080c;
}

void formatRegulatedCar(char *out, int, int index) {
    const char *race = selectedRaceCode();
    RaceDataBase scoped;
    scoped.select(carDatabaseKey(race));
    int count = raceCarCount(scoped.view());
    int unique = 0;
    for (int i = 0; i < count; ++i) {
        char name[64], other[64];
        formatRacePrizeCar(scoped.view(), name, i);
        int j;
        for (j = i + 1; j < count; ++j) {
            formatRacePrizeCar(scoped.view(), other, j);
            if (garageNamesMatch(name, other)) break;
        }
        if (j < count) continue;
        if (unique == index) {
            strcpy(out, name);
            return;
        }
        ++unique;
    }
    strcpy(out, "--");
}

ButtonList *createRegulatedCarList(void *, ButtonLabelSource *owner, const ButtonListLayout *layout,
                                   Object *parent, int horizontal, int wrap, int resources, int start) {
    const char *race = selectedRaceCode();
    int unique;
    {
        RaceDataBase scoped;
        selectRace(reinterpret_cast<RaceDatabaseView *>(&scoped), carDatabaseKey(race));
        int count = raceCarCount(reinterpret_cast<const RaceDatabaseView *>(&scoped));
        unique = 0;
        for (int i = 0; i < count; ++i) {
            char name[64], other[64];
            formatRacePrizeCar(reinterpret_cast<const RaceDatabaseView *>(&scoped), name, i);
            int j;
            for (j = i + 1; j < count; ++j) {
                formatRacePrizeCar(reinterpret_cast<const RaceDatabaseView *>(&scoped), other, j);
                if (garageNamesMatch(name, other)) break;
            }
            if (j < count) continue;
            ++unique;
        }
    }
    ButtonList *list = createLabeledButtonList(owner, layout, parent, horizontal, wrap, resources,
                                               start, unique, formatRegulatedCar);
    if (unique == 0) {
        Item *item = new Item("no_regulated_car", reinterpret_cast<const void *>(resources));
        item->setPriority(item->priority() + 100.0f);
        item->attachTo(parent);
    }
    return list;
}

MapButtonList *createMapMenuButtons(void *, ButtonListCfg *cfg, RectLayout *, void *, int, int, int mode, int start) {
    MapButtonList *list = reinterpret_cast<MapButtonList *>(
        new MapButtonListStorage(cfg->argA, cfg->argB, reinterpret_cast<PageResources *>(mode), start));
    return list;
}

void CarGoodsButtonList::populateItems(const char **names, int count, int) {
    float offset = 0.0f;
    for (int i = 0; i < count; i++) {
#if GT3_REGION_HIDDEN_CARS
        if (isCarHiddenByRegion(carDatabaseKey(names[i]))) {
            continue;
        }
#endif
        const ButtonListLayout *layout = reinterpret_cast<const ButtonListLayout *>(m_resources->findItem(names[i]));
        if (layout == 0) {
            continue;
        }
        if (m_horizontal == 0) {
            offset += layout->h * 0.5f;
        } else {
            offset += layout->w * 0.5f;
        }
        Button *btn = createListButton(layout, names[i], offset, i);
        pushBack(btn);
        if (m_horizontal == 0) {
            offset += layout->h * 0.5f;
        } else {
            offset += layout->w * 0.5f;
        }
        offset += m_spacing;
    }
}

CarGoodsButtonList *createCarGoodsButtonList(void *, ButtonListOwner *owner,
                                             const ButtonListLayout *rect, void *,
                                             int a, int b, int c, int start) {
    float h = rect->h;
    float w = rect->w;
    float cy = 448.0f - (rect->y + h * 0.5f);
    float cx = rect->x + w * 0.5f;
    CarGoodsButtonList *list = new CarGoodsButtonList(a, b, c,
                                                      owner->m_names, owner->m_count,
                                                      cx, cy, w, h,
                                                      0, start, 0);
    return list;
}

#if GT3_REGION_HIDDEN_CARS
void DealerButtonList::populateItems(const char **names, int count, int start) {
    const ButtonListLayout *layouts = reinterpret_cast<const ButtonListLayout *>(start);
    float offset = 0.0f;
    for (int i = 0; i < count; i++) {
        const ButtonListLayout *layout;
        if (layouts != 0) {
            layout = &layouts[i];
        } else {
            layout = reinterpret_cast<const ButtonListLayout *>(m_resources->findItem(names[i]));
        }
        if (layout == 0) {
            continue;
        }
        if (languageInfo == 2) {
            if (garageNamesMatch(names[i], "opel")) {
                continue;
            }
        }
        if (languageInfo != 2) {
            if (garageNamesMatch(names[i], "vauxhall")) {
                continue;
            }
        }
        if (m_horizontal == 0) {
            offset += layout->h * 0.5f;
        } else {
            offset += layout->w * 0.5f;
        }
        Button *btn = createListButton(layout, names[i], offset, i);
        btn->setVisible(0);
        pushBack(btn);
        if (m_horizontal == 0) {
            offset += layout->h * 0.5f;
        } else {
            offset += layout->w * 0.5f;
        }
        offset += m_spacing;
    }
}

DealerButtonList *createDealerButtonList(void *, ButtonListOwner *owner,
                                         const ButtonListLayout *rect, void *,
                                         int a, int b, int c, int start) {
    float h = rect->h;
    float w = rect->w;
    float cy = 448.0f - (rect->y + h * 0.5f);
    float cx = rect->x + w * 0.5f;
    DealerButtonList *list = new DealerButtonList(a, b, c,
                                                  cx, cy, w, h,
                                                  owner->m_names, owner->m_count,
                                                  0, start, 0);
    return list;
}
#endif

TopButtonList *createTopButtonList(void *, ButtonListOwner *owner,
                                   const ButtonListLayout *rect, void *,
                                   int a, int b, int c, int start) {
    float h = rect->h;
    float y = rect->y;
    float w = rect->w;
    float x = rect->x;
    float cy = 448.0f - (y + h * 0.5f);
    float cx = x + w * 0.5f;
    TopButtonList *list = new TopButtonList(a, b, c,
                                            owner->m_names, owner->m_count,
                                            cx, cy, w, h,
                                            1, start);
    return list;
}

ButtonList *createButtonList(void *, ButtonListOwner *owner,
                             const ButtonListLayout *rect, void *,
                             int a, int b, int c, int start) {
    int horiz = 1;
    if (savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus())) != 0) {
        horiz = 2;
    }
    float w = rect->w;
    float h = rect->h;
    float cx = rect->x + w * 0.5f;
    float cy = 448.0f - (rect->y + h * 0.5f);
    ButtonList *list = new ButtonList(a, b, c, cx, cy, w, h,
                                      owner->m_names, horiz, 54.0f, true, start, 0);
    return list;
}

extern const int gtmodePageCallbackCount = sizeof(gtmodePageCallbacks) / sizeof(gtmodePageCallbacks[0]);

} // namespace gt2k_menu
