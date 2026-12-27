#include "core/menu/garage_panel_entries.h"
#include "core/menu/image_gz_child.h"
#include "core/menu/named_entry.h"
#include "core/menu/page_resources.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/menu/records_control_type.h"
#include "core/menu/button_list_types.h"
#include "core/menu/records_button_list.h"
#include <string.h>

extern void *findPageChildItem(unsigned int a);

extern "C" {
struct RecordView {
    virtual void reserved1();
    virtual void reserved2();
    virtual void reserved3();
    virtual void reserved4();
    virtual void reserved5();
    virtual void reserved6();
    virtual void reserved7();
    virtual void reserved8();
    virtual void reserved9();
    virtual void setValue(int);
};

struct RecordValuePage {
    unsigned char base[652];
    RecordView *recordView;
    int recordValue;
};

void deleteSelectedRecord(RecordValuePage *pageObj);
}

namespace gt2k_menu {

struct RecordsListParent {
    unsigned char pad000[0x108];
    const int *m_ids;
};

class RecordsButtonList {
    Object m_base;
    unsigned char m_pad[0x86c - sizeof(Object)];

public:
    static void *operator new(size_t size) { return Object::operator new(size); }
    static void operator delete(void *ptr) { Object::operator delete(ptr); }
    Object *asObject() { return &m_base; }
    RecordsButtonList(int a1, int a2, int a3, void *e0, int count, int a0, void *e2, int a4, RecordsListOwner *owner, RecordsListRender *render);
};

class CallbackText;
typedef void (*TextCallback)(void *, char *, int);
static RecordsButtonList *createRecordsButtonList(RecordsListOwner *, RecordsListParent *, int, int, int, int, int, int);
CallbackText *createCallbackText(void *, unsigned int, int, unsigned int, TextCallback, int);

// The page calls these RecordsEntryCode members as plain callbacks, itself as the owner.
void formatFirstCode(void *, char *, int) __asm__("first__CQ29gt2k_menu16RecordsEntryCodePc");
void formatSecondCode(void *, char *, int) __asm__("second__CQ29gt2k_menu16RecordsEntryCodePc");
void formatThirdCode(void *, char *, int) __asm__("third__CQ29gt2k_menu16RecordsEntryCodePc");

typedef RecordsButtonList *(*ListFactory)(RecordsListOwner *, RecordsListParent *, int, int, int, int, int, int);
typedef void (*RecordAction)(RecordValuePage *);
typedef CallbackText *(*TextFactory)(void *, unsigned int, int, unsigned int, TextCallback, int);

// Page scripts name a record to place a widget that shows its callback's text.
struct TextRecord : PageRecord {
    TextRecord(const char *key, TextFactory create, TextCallback text) {
        name = key;
        fields[0] = reinterpret_cast<int>(create);
        fields[1] = reinterpret_cast<int>(text);
        fields[2] = 0;
        fields[3] = 0;
        fields[4] = 0;
    }
};

extern NamedEntry<ListFactory> g_recordsBindings[];
extern NamedEntry<RecordAction> g_recordsCallbacks[];
extern TextRecord g_recordsRecords[];

/* An entry's ten-character code, and the same three groups as the records page prints them,
   parted by dashes. */
struct EntryCode {
    char group1[4], group2[2], group3[4];
};

struct PrintedEntryCode {
    char group1[4], firstDash;
    char group2[2], secondDash;
    char group3[4], terminator;
};

class RecordsEntryCode {
    unsigned char menuData[0x28c];
    RecordsMenuArg *records;
    int rank;

    const char *code() const {
        // The eighth virtual returns the three contiguous ten-byte codes.
        return reinterpret_cast<const char *>(records->getCarColor(rank));
    }

public:
    static void format(char *out, const char *in);
    void first(char *out) const;
    void second(char *out) const;
    void third(char *out) const;
};

static RecordsButtonList *createRecordsButtonList(
    RecordsListOwner *owner, RecordsListParent *parent,
    int a, int unused3, int b, int c, int d, int e) {
    RecordsListRender *render = reinterpret_cast<RecordsListRender *>(owner->records);
    void *def = findPageChildItem(d);
    if (def == 0) {
        return 0;
    }
    int count = render->getRecordCount();
    GaragePanelEntries entries(count);
    int id = *parent->m_ids;
    for (int i = 0; i < count; ++i) {
        entries.setEntry(i, id, def, "");
    }
    RecordsButtonList *list = new RecordsButtonList(
        b, c, d, entries.field00(), count, a, entries.field08(), e, owner, render);
    ImageGzChild *child = new ImageGzChild(entries.image());
    child->attachTo(list->asObject());
    return list;
}

NamedEntry<ListFactory> g_recordsBindings[1] = {
    NamedEntry<ListFactory>("menu_records", createRecordsButtonList),
};
int g_recordsBindingCount = 1;

NamedEntry<RecordAction> g_recordsCallbacks[1] = {
    NamedEntry<RecordAction>("delete", deleteSelectedRecord),
};
int g_recordsCallbackCount = 1;

TextRecord g_recordsRecords[3] = {
    TextRecord("entry_code1", createCallbackText, formatFirstCode),
    TextRecord("entry_code2", createCallbackText, formatSecondCode),
    TextRecord("entry_code3", createCallbackText, formatThirdCode),
};
int g_recordsRecordCount = 3;

} // namespace gt2k_menu

extern "C" void deleteSelectedRecord(RecordValuePage *pageObj) {
    pageObj->recordView->setValue(pageObj->recordValue);
}

namespace gt2k_menu {

void RecordsEntryCode::format(char *out, const char *in) {
    PrintedEntryCode *printed = reinterpret_cast<PrintedEntryCode *>(out);
    const EntryCode *code = reinterpret_cast<const EntryCode *>(in);
    memcpy(printed->group1, code->group1, sizeof(code->group1));
    memcpy(printed->group2, code->group2, sizeof(code->group2));
    memcpy(printed->group3, code->group3, sizeof(code->group3));
    printed->firstDash = '-';
    printed->secondDash = '-';
    printed->terminator = '\0';
}

void RecordsEntryCode::first(char *out) const {
    format(out, code());
}

void RecordsEntryCode::second(char *out) const {
    format(out, code() + sizeof(EntryCode));
}

void RecordsEntryCode::third(char *out) const {
    format(out, code() + 2 * sizeof(EntryCode));
}

} // namespace gt2k_menu
