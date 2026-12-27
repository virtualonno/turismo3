#ifdef __GNUG__
#pragma implementation "records_buttons_deferred.h"
#endif
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/menu/records_control_type.h"
#include "core/menu/car_goods_button_list.h"
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "core/menu/item_state.h"
#include "core/menu/offset_text.h"
#include "core/menu/raw_factory.h"
#include "core/menu/records_button_list.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/pdi_cdvd_rpc.h"
#include "core/system/virtual_slot.h"
#include <string.h>

extern void playMenuSe(int soundId);
extern void formatMcDateComponents(char *, unsigned int, unsigned int, unsigned int, int);
extern void *findPageChildItem(unsigned int a);
extern "C" void updateEntryBase(void *);

namespace gt2k_menu {

struct RecordsButtonList;

struct RecordsButton : public Button {
    RecordsButtonList *owner;
    int index;
    char text[8];
    virtual void onDraw() __asm__("drawRecord__Q29gt2k_menu13RecordsButton");
    RecordsButton(RecordsButtonList *parent, void *page, void *layout,
                  float depth, int a, int b, int i);
};

} // namespace gt2k_menu

#include "records_buttons_deferred.h"

namespace gt2k_menu {

struct RecordLabels {
    RecordsButtonPosition rank, shadow, name, value, date, car, icon;
};

struct RecordsButtonList : public ButtonList {
    void *m_recordsField128;
    RecordsListOwner *page;
    RecordsMenuArg *records;
    RecordLabels labels;
    RecordsButtonList(int a, int b, int c, void *e0, int count, int d, void *e2, int e,
                      RecordsListOwner *owner, RecordsListRender *render);
    virtual Button *createListButton(const void *layout, const char *name, float offset, int index);
    virtual void decide();
    virtual void updateEntry(void *input) __asm__("updateRaceEntry");
    void openPanel(const char *name);
};

struct RecordsButtonListIter {
    pCell *cur;
    pList *list;
    RecordsButtonListIter(pList *l) : cur(l->headLink()), list(l) {}
    Button *next() {
        pCell *cell = cur;
        cur = cell ? cell->nextLink() : 0;
        return static_cast<Button *>(cell);
    }
};

RecordsButtonList::RecordsButtonList(int a, int b, int c, void *e0, int count, int d, void *e2, int e,
                                     RecordsListOwner *owner, RecordsListRender *render)
    : ButtonList(a, b, c),
      m_recordsField128(*reinterpret_cast<void *const *>(c)),
      page(owner),
      records(reinterpret_cast<RecordsMenuArg *>(render)) {
    const ButtonListLayout *layout = reinterpret_cast<const ButtonListLayout *>(d);
    const PageResources *res = reinterpret_cast<const PageResources *>(c);
    float w = layout->w;
    float h = layout->h;
    float cx = layout->x + w * 0.5f;
    float cy = 448.0f - (layout->y + h * 0.5f);
    m_posX.setPosition(cx);
    m_posY.setPosition(cy);
    m_scaleX = w;
    m_scaleY = h;
    initButtonListItems(this, reinterpret_cast<int>(e0), count, reinterpret_cast<int>(e2));
    initIndex();
    const ButtonListLayout *itemLayout = reinterpret_cast<const ButtonListLayout *>(
        findPageChildItem(reinterpret_cast<unsigned int>(res)));
    float ox = itemLayout->x + itemLayout->w * 0.5f;
    float oy = 448.0f - (itemLayout->y + itemLayout->h * 0.5f);
    labels.rank.setResource("record_rank", res);
    labels.shadow.setResource("record_rank_shadow", res);
    labels.name.setResource("record_name", res);
    labels.value.setResource("record_data", res);
    labels.date.setResource("record_date", res);
    labels.car.setResource("record_car", res);
    labels.icon.setResource("record_car_pict", res);
    labels.rank.setOrigin(ox, oy);
    labels.shadow.setOrigin(ox, oy);
    labels.name.setOrigin(ox, oy);
    labels.value.setOrigin(ox, oy);
    labels.date.setOrigin(ox, oy);
    labels.car.setOrigin(ox, oy);
    labels.icon.setOrigin(ox, oy);
    RecordsButtonListIter it(this);
    while (it.next() != 0) {
    }
}

Button *RecordsButtonList::createListButton(const void *layout, const char *name, float offset, int index) {
    RecordsButton *button = new RecordsButton(this, reinterpret_cast<void *>(m_horizontal),
                                              m_resources, offset, reinterpret_cast<int>(name),
                                              reinterpret_cast<int>(layout), index);
    button->attachTo(this);
    return button;
}

struct RecordPanel {
    unsigned int data[64];
    char name[76];
};
static RecordPanel selectedRecordPanel;

struct RecordsInput {
    char data[192];
    const VirtualSlot *vtable;
    unsigned int buttons() {
        const VirtualSlot &slot = vtable[5];
        return reinterpret_cast<unsigned int (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    int pressed(unsigned int mask) { return buttons() & mask; }
};

struct LevelButtonListView {
    void dispatchSelection(void *panel, int mode);
};

void RecordsButtonList::openPanel(const char *name) {
    RecordsButton *button = dynamic_cast<RecordsButton *>(selection());
    if (button) {
        int index = button->index;
        page->selection = index;
        selectedRecordPanel = *static_cast<const RecordPanel *>(button->m_data);
        strcpy(selectedRecordPanel.name, name);
        playMenuSe(7);
        reinterpret_cast<LevelButtonListView *>(this)->dispatchSelection(&selectedRecordPanel, 0);
    }
}

void RecordsButtonList::decide() {
    if (!size()) return;
    RecordsButton *button = dynamic_cast<RecordsButton *>(selection());
    if (!button) return;
    if (!page->records->canEditName(button->index))
        openPanel("can_not_delete");
    else if (static_cast<RecordsInput *>(m_recordsField128)->pressed(0x10000))
        openPanel("select_panel_code");
    else
        openPanel("select_panel_normal");
}

void RecordsButtonList::updateEntry(void *) {
    updateEntryBase(this);
}

RecordsButton::RecordsButton(RecordsButtonList *parent, void *page, void *layout,
                             float depth, int a, int b, int i)
    : Button(parent, reinterpret_cast<int>(page), depth,
             reinterpret_cast<PageResources *>(layout),
             reinterpret_cast<const void *>(a), reinterpret_cast<const char *>(b), 1, i) {
    owner = parent;
    index = i;
    pdistd::sprintf(text, "%d", i + 1);
}

void RecordsButton::onDraw() {
    beginDraw();
    if (!clipped()) {
        drawItem();
        RecordsMenuArg *records = owner->records;
        RecordLabels *fields = &owner->labels;
        float x = m_posX.getPosition();
        float y = m_posY.getPosition();
        fields->shadow.drawAt(x, y, text);
        fields->rank.drawAt(x, y, text);
        fields->name.drawAt(x, y, records->getDate(index));
        char value[64], date[64], car[128];
        fields->value.drawAt(x, y, records->formatRecord(index, value));
        unsigned int timestamp = records->getDriver(index);
        if (!timestamp) {
            strcpy(date, "\177\177/\177\177/\177\177");
        } else {
            CdClock clock;
            pdicdvd::decodeClockGmt(&clock, timestamp);
// Japan always shows year/month/day; later releases use the shared date formatter.
#if !GT3_LOCALIZED_TEXT
            date[0] = '0' + (clock.year >> 4);
            date[1] = '0' + (clock.year & 15);
            date[2] = '/';
            date[3] = '0' + (clock.month >> 4);
            date[4] = '0' + (clock.month & 15);
            date[5] = '/';
            date[6] = '0' + (clock.day >> 4);
            date[7] = '0' + (clock.day & 15);
            date[8] = 0;
#else
            formatMcDateComponents(date, (clock.day >> 4) * 10 + (clock.day & 15),
                                   (clock.month >> 4) * 10 + (clock.month & 15),
                                   (clock.year >> 4) * 10 + (clock.year & 15), 0);
#endif
        }
        fields->date.drawAt(x, y, date);
        if (records->hasCarColumn()) {
            fields->car.drawAt(x, y, records->formatCarName(index, car));
            fields->icon.drawAt(x, y, "");
        }
        drawOverlay();
    }
    endDraw();
}

void OffsetText::drawAt(float dx, float dy, const char *text) {
    item.m_posX.setPosition(x + dx);
    item.m_posY.setPosition(y + dy);
    item.setText(text);
    item.Item::onDraw();
}

void RecordsButtonPosition::setOrigin(float left, float top) {
    x = item.m_posX.position - left;
    y = item.m_posY.position - top;
}

} // namespace gt2k_menu

struct RecordSectionState {
    unsigned char base[304];
    int count;
    unsigned char entries[4];
};

ee_u64 recordSectionEntries(unsigned int param_0) {
    return (int)((RecordSectionState *)param_0)->entries;
}

ee_u64 recordSectionCount(unsigned int param_0) {
    return ((RecordSectionState *)param_0)->count;
}
