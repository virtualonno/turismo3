#include <stdlib.h>
#include <string.h>
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "core/garage/garage_car_info.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/callback_item.h"
#include "core/menu/garage_button_list.h"
#include "core/menu/item_state.h"
#include "core/menu/menu_color.h"
#include "core/menu/page_resources.h"
#include "core/menu/rtti_base_desc.h"
#include "core/race/race_units.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/virtual_slot.h"
#include "core/menu/menu_vtable_slots.h"

using gt2k_menu::GarageButton;

int savedGarageCarCount(unsigned int garage);
void *savedGarageCarAt(unsigned int garage, int index) __asm__("savedGarageCarAt__FUii");
void *savedGarageSelectedCar(unsigned int garage) __asm__("savedGarageSelectedCar__FUi");
const void *findPageItemResourceTexture(unsigned int resources, unsigned int def);
struct GarageEntryView;
struct GarageCarEntry;
struct EquipmentStringTables;
unsigned carEntryColorFlags(GarageEntryView *entry, unsigned flags);
const char *carMakerName(const EquipmentStringTables *car);
const char *getEntryAspirationName(const void *spec);
const char *getEntryDriveTypeName(const void *spec);
int equipmentCarFlags(const void *parts);
int getCarPrice(void *spec);
void formatCreditsString(char *out, long long credits);
int formatTextBuffer(char *dst, const char *format, ...);
void playMenuSe(int soundId);
void carEntryPower(GarageCarEntry *entry, int *power, int *rpm);

typedef int (*GarageCompare)(const void *, const void *);

extern "C" {
void setResource__Q29gt2k_menu9ItemStatePCQ29gt2k_menu7ItemDefPCQ29gt2k_menu14ItemTextureArg(void *, void *, void *);
void attachTo__Q29gt2k_menu6ObjectPQ29gt2k_menu6Object(void *, void *);
void resetScroll__Q29gt2k_menu10ButtonList(void *);
void updateEntryBase(void *, void *);
void dispatchSelection__Q29gt2k_menu19LevelButtonListViewPvi(void *, void *, int);
void sortButtonList(void *, GarageCompare);
void setActiveStatusSlot__FUiUi(void *, void *) __asm__("setActiveStatusSlot__FUiUi");
void *savedGarageSelectedCarRaw(void *) __asm__("savedGarageSelectedCar__FUi");
GarageCarEntry *savedGarageCarAt__FUii(void *, int) __asm__("savedGarageCarAt__FUii");
void destroyGarageItemBase(void *, int) __asm__("_$_Q29gt2k_menu4Item");
void destroyGarageButtonBase(void *, int) __asm__("_$_Q29gt2k_menu6Button");
void destroyGarageButtonListBase(void *, int) __asm__("_$_Q29gt2k_menu10ButtonList");
void deleteGarageObject(void *) __asm__("__dl__Q29gt2k_menu6ObjectPv");
void *buttonListTypeFn(void) __asm__("__tfQ29gt2k_menu10ButtonList");
void *buttonTypeFn(void) __asm__("__tfQ29gt2k_menu6Button");
extern int __tiQ29gt2k_menu10ButtonList[4];
extern int __tiQ29gt2k_menu6Button[4];
}

namespace gt2k_menu {
int compareGarageAcquisition(const void *, const void *);
int compareGarageModel(const void *, const void *);
int compareGarageDescription(const void *, const void *);
int compareGarageColor(const void *, const void *);
int compareGarageResale(const void *, const void *);
int compareGarageDistance(const void *, const void *);
int compareGaragePower(const void *, const void *);
int compareGarageDriveType(const void *, const void *);
int compareGarageAspiration(const void *, const void *);
int compareMenuColors(const MenuColor &a, const MenuColor &b);
}

GarageCompare garageSortFunctions[9] = {
    gt2k_menu::compareGarageAcquisition, gt2k_menu::compareGarageModel,
    gt2k_menu::compareGarageDescription, gt2k_menu::compareGarageColor,
    gt2k_menu::compareGarageResale, gt2k_menu::compareGarageDistance,
    gt2k_menu::compareGaragePower, gt2k_menu::compareGarageDriveType,
    gt2k_menu::compareGarageAspiration,
};

struct CarEntry {
    unsigned int raw[64];
    char label[76];
};
// Trailing padding matches the 336-byte .bss slot preceding frontResponse.
struct SelectedGarageEntrySlot {
    CarEntry entry;
    unsigned int reserved;
};
static SelectedGarageEntrySlot selectedGarageEntry __attribute__((aligned(16)));

struct GarageBarMetrics {
    unsigned char objectHeader[40];
    float centerX;
    unsigned char verticalSpring[12];
    float width;
};

struct SortModeHolder {
    int mode;
    int minMode;
    int maxMode;
    int clampMode;
    int wrapped;
    const VirtualSlot *vtable;
    int step(int dir) {
        const VirtualSlot &slot = vtable[4];
        return reinterpret_cast<int (*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, dir);
    }
};

struct InputCtrlVtbl {
    char inputState[192];
    const VirtualSlot *vtable;
    int getButtons() {
        const VirtualSlot &slot = vtable[6];
        return reinterpret_cast<int (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct InputCtrl : InputCtrlVtbl {
    char buttonState[40];
    int cancelPressed;
};

struct GarageMenuControl {
    char inputState[224];
    int leftPressed;
    int rightPressed;
};

struct CursorRange {
    int cur;
    int minVal;
    int maxVal;
};

struct GarageCarListVtbl {
    char objectHeader[28];
    const VirtualSlot *vtable;
    GarageButton *getCurrent() {
        const VirtualSlot &slot = vtable[9];
        return reinterpret_cast<GarageButton *(*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct GarageCarListBase : GarageCarListVtbl {
    char drawableState[144];
    gt2k_menu::pList btnList;
    void *horizontal;
    void *wrap;
    void *resources;
    char scrollState[8];
    CursorRange cursor;
    char listState[76];
    void *garage;
    const char *title;
    GarageMenuControl *control;
    char markItem[256];
    char colorItem[256];
    SortModeHolder *sortHolder;
    int sortMode;
};

struct GarageButtonCtor {
    char data[956];
    void *operator new(unsigned int sz) { return gt2k_menu::Object::operator new(sz); }
    void operator delete(void *p) { gt2k_menu::Object::operator delete(p); }
    GarageButtonCtor(void *garagePtr, void *owner, void *horizontal, void *resources, float fval,
                     void *layout, void *name, void *mark, void *color, int idx,
                     void *holder)
        __asm__("__Q29gt2k_menu12GarageButtonPvPQ29gt2k_menu10ButtonListiPQ29gt2k_menu13PageResourcesfPCvPCcPQ29gt2k_menu4ItemT8iT1");
};

struct GarageButtonListLayout {
    unsigned char objectHeader[28];
    void *vtable;
    unsigned char drawableState[184 - 32];
    void *listVtable;
    unsigned char listState[308 - 188];
    unsigned char markItem[256];
    unsigned char colorItem[256];
};

struct GarageButtonLayout {
    unsigned char objectHeader[28];
    void *vtable;
    unsigned char itemState[264 - 32];
    void *cellVtable;
    unsigned char buttonState[368 - 268];
    unsigned char primaryLabel[256];
    unsigned char secondaryLabel[256];
};

extern const VirtualSlot garageButtonListListVtable[3]
    __asm__("_vt$Q29gt2k_menu16GarageButtonList$Q29gt2k_menut4List1ZQ29gt2k_menu6Button");
extern const VirtualSlot garageButtonListVtable[14] __asm__("_vt$Q29gt2k_menu16GarageButtonList");
extern const VirtualSlot garageButtonCellVtable[4]
    __asm__("_vt$Q29gt2k_menu12GarageButton$Q29gt2k_menut4Cell1ZQ29gt2k_menu6Button");
extern const VirtualSlot garageButtonVtable[19] __asm__("_vt$Q29gt2k_menu12GarageButton");

extern "C" {
int garageCarListSortMode(GarageCarListBase *list);
void sortGarageCarList(GarageCarListBase *list);
GarageButtonCtor *createGarageButton(GarageCarListBase *list, void *name, void *layout, int idx, float fval);
int selectedGarageButtonIndex(GarageCarListBase *list);
void selectGarageButton(GarageCarListBase *list);
void updateGarageCarList(GarageCarListBase *list, InputCtrl *input);
void setGarageButtonLabels(GarageButton *btn, void *primaryDef, void *primaryTex,
                           void *secondaryDef, void *secondaryTex);
void *garageButtonEntry(GarageButton *btn);
}

float garageBarPercentPosition(unsigned int barAddr, float percent);

extern "C" int garageCarListSortMode(GarageCarListBase *list) {
    return list->sortHolder->mode;
}

namespace gt2k_menu {

struct GarageButtonCursor {
    pCell *current;
    pList *list;

    GarageButtonCursor(pList *l) : current(l->headLink()), list(l) {}
    Button *next() {
        pCell *cell = current;
        current = cell ? cell->nextLink() : 0;
        return static_cast<Button *>(static_cast<Cell<Button> *>(cell));
    }
};

static inline bool outsideRange(const SmartIndexT<int> *index, int value) {
    return value < index->m_min || value >= index->m_max;
}

struct GarageListEntry {
    void *links[4];
    GarageCarInfo spec;

    unsigned int color() {
        return carEntryColorFlags(reinterpret_cast<GarageEntryView *>(this), 0x80000000u);
    }
};

struct GarageSortEntry {
    void *links[4];
    GarageCarInfo spec;
    int present;
    int index;

    unsigned color() {
        return carEntryColorFlags(reinterpret_cast<GarageEntryView *>(this), 0x80000000u);
    }
    int resalePrice() { return getCarPrice(&spec) / 4; }
    unsigned int distance() { return spec.service.engine.displayDistance(); }
};

enum GarageSortMode {
    SortByPower,
    SortByResale,
    SortByMaker,
    SortByDistance,
    SortByDriveType,
    SortByAspiration
};

static inline void setItemColor(Item *item, int corner, const MenuColor &color) {
    MenuColor *tint = reinterpret_cast<MenuColor *>(item->m_colors[corner]);
    tint->r = color.r;
    tint->g = color.g;
    tint->b = color.b;
    tint->a = color.a;
}

static inline void setItemColorPacked(unsigned int rgba, Item *item) {
    setItemColor(item, 0, MenuColor(rgba));
    setItemColor(item, 1, MenuColor(rgba));
    setItemColor(item, 2, MenuColor(rgba));
    setItemColor(item, 3, MenuColor(rgba));
}

static inline void drawColorBar(unsigned int rgba, Item *bar, const Item *button) {
    setItemColorPacked(rgba, bar);
    bar->m_scaleX = 8.0f;
    bar->m_scaleY = button->m_scaleY;
    bar->m_posX.setPosition(button->m_posX.getPosition() - button->m_scaleX * 0.5f + 4.0f);
    bar->m_posY.setPosition(button->m_posY.getPosition());
    bar->onDraw();
}

static inline GarageButton *sortButton(const void *slot) {
    return *static_cast<GarageButton *const *>(slot);
}

static inline GarageSortEntry *sortEntry(GarageButton *button) {
    return static_cast<GarageSortEntry *>(garageButtonEntry(button));
}

GarageButtonList::GarageButtonList(void *garage, const char *title, int horizontal, int wrap, PageResources *resources,
                                   const char **names, int count, const ButtonListLayout *layout, int flags,
                                   int start, int sortMode, int *order)
    : ButtonList(horizontal, wrap, reinterpret_cast<int>(resources)),
      m_garage(garage), m_title(title), m_control(*reinterpret_cast<GarageMenuControl **>(resources)) {
    m_order = order;
    m_sortMode = sortMode;
    float width = layout->w;
    float height = layout->h;
    float x = layout->x + width * 0.5f;
    float y = 448.0f - (layout->y + height * 0.5f);
    m_posX.setPosition(x);
    m_posY.setPosition(y);
    m_scaleX = width;
    m_scaleY = height;
    initButtonListItems(this, reinterpret_cast<int>(names), count, flags);
    initIndex();
    if (start == 0 || outsideRange(&m_index, start)) {
        do {
            unsigned char *status = reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x307c8;
            void *ridden = *reinterpret_cast<void **>(status + 0x538);
            start = -1;
            for (int i = 0; i < savedGarageCarCount(reinterpret_cast<unsigned int>(m_garage)); ++i) {
                if (savedGarageCarAt(reinterpret_cast<unsigned int>(m_garage), i) == ridden)
                    start = i;
            }
            if (start != -1)
                break;
            start = 0;
            void *current = savedGarageSelectedCar(reinterpret_cast<unsigned int>(m_garage));
            if (current) {
                for (int i = 0; i < savedGarageCarCount(reinterpret_cast<unsigned int>(m_garage)); ++i) {
                    if (savedGarageCarAt(reinterpret_cast<unsigned int>(m_garage), i) == current)
                        start = i;
                }
            }
        } while (0);
    }
    m_index.setValue(start);
    reinterpret_cast<ItemState *>(&m_mark)->setResourceByName("mark", resources);
    reinterpret_cast<ItemState *>(&m_color)->setResourceByName("color", resources);
    CallbackItem *caption = new CallbackItem(6, reinterpret_cast<int (*)(void *)>(garageCarListSortMode), this);
    ResourceChild *power = resources->hiddenChild("power");
    caption->setItem(power, resources, 0);
    if (power)
        caption->setPriority(reinterpret_cast<const float *>(power)[19]);
    caption->setItem(resources->hiddenChild("price"), resources, 1);
    caption->setItem(resources->hiddenChild("maker"), resources, 2);
    caption->setItem(resources->hiddenChild("distance"), resources, 3);
    caption->setItem(resources->hiddenChild("drive"), resources, 4);
    caption->setItem(resources->hiddenChild("aspiration"), resources, 5);
    caption->attachTo(this);
    const void *info = resources->hiddenChild("info");
    const void *infoTexture = 0;
    if (info)
        infoTexture = findPageItemResourceTexture(reinterpret_cast<unsigned int>(resources), reinterpret_cast<unsigned int>(info));
    const void *infoAlt = resources->hiddenChild("info_a");
    const void *infoAltTexture = 0;
    if (infoAlt)
        infoAltTexture = findPageItemResourceTexture(reinterpret_cast<unsigned int>(resources), reinterpret_cast<unsigned int>(infoAlt));
    GarageButtonCursor cursor(this);
    while (Button *button = cursor.next())
        setGarageButtonLabels(static_cast<GarageButton *>(button), const_cast<void *>(info),
                              const_cast<void *>(infoTexture), const_cast<void *>(infoAlt),
                              const_cast<void *>(infoAltTexture));
}

} // namespace gt2k_menu

extern "C" void sortGarageCarList(GarageCarListBase *list) {
    resetScroll__Q29gt2k_menu10ButtonList(list);
    sortButtonList(list, garageSortFunctions[list->sortMode]);
}

extern "C" GarageButtonCtor *createGarageButton(GarageCarListBase *list, void *name, void *layout, int idx, float fval) {
    GarageButtonCtor *btn = new GarageButtonCtor(
        list->garage, list, list->horizontal, list->resources, fval, layout, name,
        &list->markItem, &list->colorItem, idx, list->sortHolder);
    attachTo__Q29gt2k_menu6ObjectPQ29gt2k_menu6Object(btn, list);
    return btn;
}

extern "C" int selectedGarageButtonIndex(GarageCarListBase *list) {
    GarageButton *btn = list->getCurrent();
    if (btn)
        return btn->index;
    return 0;
}

extern "C" void selectGarageButton(GarageCarListBase *list) {
    GarageButton *btn = list->getCurrent();
    if (!btn)
        return;
    selectedGarageEntry.entry = *static_cast<const CarEntry *>(btn->m_data);
    strcpy(selectedGarageEntry.entry.label, list->title);
    playMenuSe(3);
    dispatchSelection__Q29gt2k_menu19LevelButtonListViewPvi(list, &selectedGarageEntry.entry, 0);
}

extern "C" void updateGarageCarList(GarageCarListBase *list, InputCtrl *input) {
    if (!list->btnList.size())
        return;
    int changed = 0;
    if (list->control->leftPressed)
        changed = list->sortHolder->step(-1);
    if (list->control->rightPressed)
        changed = list->sortHolder->step(1);
    if (changed)
        playMenuSe(3);
    if (list->title && (input->getButtons() & 0x10)) {
        void *car = savedGarageCarAt__FUii(list->garage, list->cursor.cur);
        if (car)
            setActiveStatusSlot__FUiUi((char *)list->garage + 0x307c8, car);
        selectGarageButton(list);
        return;
    }
    if (input->cancelPressed) {
        void *car = savedGarageSelectedCarRaw(list->garage);
        if (car) {
            setActiveStatusSlot__FUiUi((char *)list->garage + 0x307c8, car);
        } else {
            void *first = savedGarageCarAt__FUii(list->garage, 0);
            if (first)
                setActiveStatusSlot__FUiUi((char *)list->garage + 0x307c8, first);
        }
    }
    updateEntryBase(list, input);
}

namespace gt2k_menu {

GarageButton::GarageButton(void *source, ButtonList *owner, int horizontal, PageResources *resources,
                           float offset, const void *layout, const char *name, Item *mark, Item *color,
                           int entryIndex, void *holder)
    : Button(owner, horizontal, offset, resources, layout, name, 1, entryIndex),
      garage(source), index(entryIndex), markItem(mark), colorItem(color),
      primaryLabel(0, 0), secondaryLabel(0, 0), sortHolder(holder) {
    carEntryPower(savedGarageCarAt__FUii(garage, index), &power, &powerRpm);
}

} // namespace gt2k_menu

extern "C" void setGarageButtonLabels(GarageButton *btn, void *primaryDef, void *primaryTex,
                                      void *secondaryDef, void *secondaryTex) {
    setResource__Q29gt2k_menu9ItemStatePCQ29gt2k_menu7ItemDefPCQ29gt2k_menu14ItemTextureArg(
        &btn->primaryLabel, primaryDef, primaryTex);
    setResource__Q29gt2k_menu9ItemStatePCQ29gt2k_menu7ItemDefPCQ29gt2k_menu14ItemTextureArg(
        &btn->secondaryLabel, secondaryDef, secondaryTex);
}

extern "C" void *garageButtonEntry(GarageButton *btn) {
    return savedGarageCarAt__FUii(btn->garage, btn->index);
}

float garageBarPercentPosition(unsigned int barAddr, float percent) {
    struct GarageBarMetrics *bar = (struct GarageBarMetrics *)barAddr;
    float span = bar->width;
    return bar->centerX - span * 0.5f + span * percent / 100.0f;
}

namespace gt2k_menu {

void GarageButton::onDraw() {
    GarageListEntry *entry = static_cast<GarageListEntry *>(garageButtonEntry(this));
    beginDraw();
    if (!clipped()) {
        drawItem();
        if (entry == savedGarageSelectedCar(reinterpret_cast<unsigned int>(garage))) {
            Item *mark = markItem;
            mark->m_posX.setPosition(m_posX.getPosition() + m_scaleX * 0.5f - mark->m_scaleX * 0.5f - 164.0f);
            mark->m_posY.setPosition(m_posY.getPosition());
            mark->onDraw();
        }

        drawColorBar(entry->color(), colorItem, this);

        Item *label = m_selected == 0 ? &primaryLabel : &secondaryLabel;
        label->m_posX.setPosition(m_posX.getPosition() + m_scaleX * 0.5f - 80.0f);
        label->m_posY.setPosition(m_posY.getPosition());
        switch (*reinterpret_cast<const int *>(sortHolder)) {
        case SortByPower: {
#if !GT3_CONVERTED_UNITS
            pdistd::sprintf(text, "%dps", power);
#else
            const char *unit = raceUnits.powerLabel();
            pdistd::sprintf(text, "%d%s", power, unit);
#endif
            label->setText(text);
            break;
        }
        case SortByResale:
            if ((equipmentCarFlags(&entry->spec) >> 1) & 1) {
                label->setText("-");
            } else {
                formatCreditsString(text, getCarPrice(&entry->spec) / 4);
                label->setText(text);
            }
            break;
        case SortByMaker:
            label->setText(carMakerName(reinterpret_cast<const EquipmentStringTables *>(&entry->spec)));
            break;
        case SortByDistance: {
            char distance[64];
            char *out = distance;
            const char *format = "%.1t%s";
            unsigned int dist = entry->spec.service.engine.displayDistance();
            formatTextBuffer(out, format, dist, raceUnits.distanceLabel());
            label->setText(out);
            break;
        }
        case SortByDriveType:
            label->setText(getEntryDriveTypeName(&entry->spec));
            break;
        case SortByAspiration:
            label->setText(getEntryAspirationName(&entry->spec));
            break;
        }
        label->onDraw();
        drawOverlay();
    }
    endDraw();
}

int compareGaragePower(const void *lhs, const void *rhs) {
    GarageButton *a = sortButton(lhs);
    GarageButton *b = sortButton(rhs);
    if (a->power > b->power) return -1;
    return a->power < b->power;
}

int compareGarageResale(const void *lhs, const void *rhs) {
    GarageButton *a = sortButton(lhs);
    GarageButton *b = sortButton(rhs);
    GarageSortEntry *first = sortEntry(a);
    GarageSortEntry *second = sortEntry(b);
    if (first->resalePrice() > second->resalePrice()) return -1;
    return first->resalePrice() < second->resalePrice();
}

int compareGarageDescription(const void *lhs, const void *rhs) {
    GarageButton *a = sortButton(lhs);
    GarageButton *b = sortButton(rhs);
    GarageSortEntry *first = sortEntry(a);
    GarageSortEntry *second = sortEntry(b);
    return strcmp(carMakerName(reinterpret_cast<const EquipmentStringTables *>(&first->spec)),
                  carMakerName(reinterpret_cast<const EquipmentStringTables *>(&second->spec)));
}

int compareGarageAcquisition(const void *lhs, const void *rhs) {
    GarageButton *a = sortButton(lhs);
    GarageButton *b = sortButton(rhs);
    GarageSortEntry *first = sortEntry(a);
    GarageSortEntry *second = sortEntry(b);
    if (first->index > second->index) return -1;
    return first->index < second->index;
}

int compareGarageColor(const void *lhs, const void *rhs) {
    GarageButton *a = sortButton(lhs);
    GarageButton *b = sortButton(rhs);
    GarageSortEntry *first = sortEntry(a);
    GarageSortEntry *second = sortEntry(b);
    MenuColor left(first->color());
    MenuColor right(second->color());
    return compareMenuColors(right, left);
}

int compareGarageDistance(const void *lhs, const void *rhs) {
    GarageButton *a = sortButton(lhs);
    GarageButton *b = sortButton(rhs);
    GarageSortEntry *first = sortEntry(a);
    GarageSortEntry *second = sortEntry(b);
    if (first->distance() > second->distance()) return -1;
    return first->distance() < second->distance();
}

int compareGarageModel(const void *lhs, const void *rhs) {
    GarageButton *a = sortButton(lhs);
    GarageButton *b = sortButton(rhs);
    GarageSortEntry *first = sortEntry(a);
    GarageSortEntry *second = sortEntry(b);
    return strcmp(first->spec.modelId(), second->spec.modelId());
}

int compareGarageDriveType(const void *lhs, const void *rhs) {
    GarageButton *a = sortButton(lhs);
    GarageButton *b = sortButton(rhs);
    GarageSortEntry *first = sortEntry(a);
    GarageSortEntry *second = sortEntry(b);
    return strcmp(getEntryDriveTypeName(&first->spec), getEntryDriveTypeName(&second->spec));
}

int compareGarageAspiration(const void *lhs, const void *rhs) {
    GarageButton *a = sortButton(lhs);
    GarageButton *b = sortButton(rhs);
    GarageSortEntry *first = sortEntry(a);
    GarageSortEntry *second = sortEntry(b);
    return strcmp(getEntryAspirationName(&first->spec), getEntryAspirationName(&second->spec));
}

void GarageButtonList::sort(int (*compare)(const void *, const void *)) {
    int count = size();
    GarageButton **buttons = (GarageButton **)__builtin_alloca(count * sizeof(GarageButton *));
    int i;
    for (i = 0; i < count; ++i)
        buttons[i] = static_cast<GarageButton *>(at(i));
    clear();
    qsort(buttons, count, sizeof(GarageButton *), compare);
    for (i = 0; i < count; ++i)
        pushBack(buttons[i]);
}

int GarageButtonList::firstIndex() const {
    return m_order[0];
}

} // namespace gt2k_menu

__asm__(".comm __tiQ29gt2k_menu12GarageButton,16,16\n.comm __tiQ29gt2k_menu16GarageButtonList,16,16");

extern "C" {
void slot___tfQ29gt2k_menu16GarageButtonList() __asm__("__tfQ29gt2k_menu16GarageButtonList");
void slot_destroyGarageButtonList() __asm__("destroyGarageButtonList__FPvi");
void slot_sort__Q29gt2k_menu16GarageButtonListPFPCvPCv_i()
    __asm__("sort__Q29gt2k_menu16GarageButtonListPFPCvPCv_i");
void slot_createGarageButton() __asm__("createGarageButton");
void slot_scrollOffsetForCenter__Q29gt2k_menu10ButtonList()
    __asm__("scrollOffsetForCenter__Q29gt2k_menu10ButtonList");
void slot_sortGarageCarList() __asm__("sortGarageCarList");
void slot_selectedGarageButtonIndex() __asm__("selectedGarageButtonIndex");
void slot_updateGarageCarList() __asm__("updateGarageCarList");

void slot___tfQ29gt2k_menu12GarageButton() __asm__("__tfQ29gt2k_menu12GarageButton");
void slot_destroyGarageButton() __asm__("destroyGarageButton__FPvi");
void slot___lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell()
    __asm__("__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot___ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell()
    __asm__("__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot_onUpdate__Q29gt2k_menu6Button() __asm__("onUpdate__Q29gt2k_menu6Button");
void slot_onDraw__Q29gt2k_menu12GarageButton() __asm__("onDraw__Q29gt2k_menu12GarageButton");
void slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv()
    __asm__("startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv");
void slot_playButtonDecideEffect__9gt2k_menuPQ29gt2k_menu6Button()
    __asm__("playButtonDecideEffect__9gt2k_menuPQ29gt2k_menu6Button");
}

const VirtualSlot garageButtonListListVtable[3] __attribute__((aligned(8))) = {
    { -176, 0, slot___tfQ29gt2k_menu16GarageButtonList },
    { -176, 0, slot_destroyGarageButtonList },
    { -176, 0, slot_sort__Q29gt2k_menu16GarageButtonListPFPCvPCv_i },
};

const VirtualSlot garageButtonListVtable[14] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu16GarageButtonList),
    VIRTUAL_SLOT(destroyGarageButtonList),
    VIRTUAL_SLOT(onUpdate__Q29gt2k_menu10ButtonList),
    VIRTUAL_SLOT(onDraw__Q29gt2k_menu8Drawable),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(onReserved__Q29gt2k_menu6Objecti),
    VIRTUAL_SLOT(createGarageButton),
    VIRTUAL_SLOT(initButtonListItems__9gt2k_menuPviii),
    VIRTUAL_SLOT(scrollOffsetForCenter__Q29gt2k_menu10ButtonList),
    VIRTUAL_SLOT(currentButton__Q29gt2k_menu10ButtonList),
    VIRTUAL_SLOT(sortGarageCarList),
    VIRTUAL_SLOT(selectedGarageButtonIndex),
    VIRTUAL_SLOT(updateLevelBase__9gt2k_menuPv),
    VIRTUAL_SLOT(updateGarageCarList),
};

const VirtualSlot garageButtonCellVtable[4] __attribute__((aligned(8))) = {
    { -256, 0, slot___tfQ29gt2k_menu12GarageButton },
    { -256, 0, slot_destroyGarageButton },
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
};

const VirtualSlot garageButtonVtable[19] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu12GarageButton),
    VIRTUAL_SLOT(destroyGarageButton),
    VIRTUAL_SLOT(onUpdate__Q29gt2k_menu6Button),
    VIRTUAL_SLOT(onDraw__Q29gt2k_menu12GarageButton),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv),
    VIRTUAL_SLOT(onScaleHook__Q29gt2k_menu5Image),
    VIRTUAL_SLOT(onStartHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onEndHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(carGoodsButtonSlot9Noop),
    VIRTUAL_SLOT(setCarGoodsVisible__FUiUi),
    VIRTUAL_SLOT(menuButtonBind),
    VIRTUAL_SLOT(onCarGoodsPad__Fv),
    VIRTUAL_SLOT(menuButtonCancel),
    VIRTUAL_SLOT(menuButtonOnLeave),
    VIRTUAL_SLOT(menuButtonActivate),
    VIRTUAL_SLOT(playButtonDecideEffect__9gt2k_menuPQ29gt2k_menu6Button),
    VIRTUAL_SLOT(garage_button_blink),
    VIRTUAL_SLOT(garage_button_fade),
};

extern "C" {
extern int __tiQ29gt2k_menu12GarageButton[4];
extern int __tiQ29gt2k_menu16GarageButtonList[4];
extern const RttiBaseDesc garageButtonListBaseDesc[];
extern const RttiBaseDesc garageButtonBaseDesc[];

void *garageButtonListTypeFn(void) __asm__("__tfQ29gt2k_menu16GarageButtonList");
void *garageButtonListTypeFn(void) {
    if (!__tiQ29gt2k_menu16GarageButtonList[0]) {
        buttonListTypeFn();
        __rtti_class(__tiQ29gt2k_menu16GarageButtonList, "Q29gt2k_menu16GarageButtonList",
                     garageButtonListBaseDesc, 1);
    }
    return __tiQ29gt2k_menu16GarageButtonList;
}

const RttiBaseDesc garageButtonListBaseDesc[1] = {
    { __tiQ29gt2k_menu10ButtonList, 0x40000000u },
};
}

void destroyGarageButtonList(void *obj, int flags) {
    GarageButtonListLayout *list = static_cast<GarageButtonListLayout *>(obj);
    list->listVtable = const_cast<VirtualSlot *>(garageButtonListListVtable);
    list->vtable = const_cast<VirtualSlot *>(garageButtonListVtable);
    destroyGarageItemBase(list->colorItem, 2);
    destroyGarageItemBase(list->markItem, 2);
    destroyGarageButtonListBase(obj, 0);
    if (flags & 1) {
        deleteGarageObject(obj);
    }
}

ee_u64 garageButtonSortHolder(unsigned int objectAddr) {
    return (int)*(unsigned int *)(unsigned char *)(objectAddr + 948);
}

ee_u64 garageButtonIndex(unsigned int objectAddr) {
    return (int)*(unsigned int *)(unsigned char *)(objectAddr + 356);
}

extern "C" {
void *garageButtonTypeFn(void) __asm__("__tfQ29gt2k_menu12GarageButton");
void *garageButtonTypeFn(void) {
    if (!__tiQ29gt2k_menu12GarageButton[0]) {
        buttonTypeFn();
        __rtti_class(__tiQ29gt2k_menu12GarageButton, "Q29gt2k_menu12GarageButton",
                     garageButtonBaseDesc, 1);
    }
    return __tiQ29gt2k_menu12GarageButton;
}

const RttiBaseDesc garageButtonBaseDesc[1] = {
    { __tiQ29gt2k_menu6Button, 0x40000000u },
};
}

void destroyGarageButton(void *obj, int flags) {
    GarageButtonLayout *button = static_cast<GarageButtonLayout *>(obj);
    button->cellVtable = const_cast<VirtualSlot *>(garageButtonCellVtable);
    button->vtable = const_cast<VirtualSlot *>(garageButtonVtable);
    destroyGarageItemBase(button->secondaryLabel, 2);
    destroyGarageItemBase(button->primaryLabel, 2);
    destroyGarageButtonBase(obj, 0);
    if (flags & 1) {
        deleteGarageObject(obj);
    }
}
