#ifndef CORE_GARAGE_GAME_STATUS_LAYOUT_H
#define CORE_GARAGE_GAME_STATUS_LAYOUT_H

#include "core/garage/garage_car_base_info.h"
#include "core/garage/garage_car_cell.h"
#include "core/garage/named_value.h"
#include "core/garage/record_entry_array.h"
#include "core/garage/status_slots.h"
#include "core/menu/object_layouts.h"
#include "core/menu/plist.h"
#include "core/race/saved_garage.h"
#include "core/system/serialize.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"

extern "C" {
extern void *gameStatusPlayerPtr(void *player);
extern void clear__Q29gt2k_menu5pList(void *);
extern void destroyCellValue(void *, int) __asm__("_$_14CarInformation");
extern char garageCarCellVt[] __asm__("_vt$Q29gt2k_menut4Cell1Z9GarageCar");
extern char garageCarVt[] __asm__("_vt$9GarageCar");
extern char garageCarInfoVt[] __asm__("_vt$9GarageCar$14CarInformation");
extern char wheelListVtable[];
extern char wheelListBaseVtable[];
extern char carListVtable[];
extern char carListBaseVtable[];
}

struct EntryFlags : CourseFlags {
    EntryFlags() { gameStatusPlayerPtr(this); }
};

struct CellVEntry {
    short delta;
    short index;
    void (*fn)(void *, int);
};

static inline void destroyCellSlot(void *obj) {
    const CellVEntry *vt = *reinterpret_cast<const CellVEntry *const *>(reinterpret_cast<char *>(obj) + 8);
    vt[1].fn(reinterpret_cast<char *>(obj) + vt[1].delta, 0);
}

struct SessionCarCell : public gt2k_menu::pCell {
    unsigned char body[0x200 - 0x0c];
    SessionCarCell();
    ~SessionCarCell() {
        CarCellLayout *cell = carCellLayout(this);
        cell->carDispatch = garageCarInfoVt;
        cell->cell.dispatch = garageCarVt;
        destroyCellValue(cell->car, 0);
        cell->cell.dispatch = garageCarCellVt;
    }
    virtual bool operator<(const gt2k_menu::pCell *other) const;
};

struct GarageListLinks {
    void *m_head;
    void *m_tail;
    char *m_vtable;
    ~GarageListLinks() __asm__("_$_Q29gt2k_menu5pList");
};

#ifndef GT3_CORE_GARAGE_GARAGE_CAR_LIST_H
struct GarageCarList : GarageListLinks {
    GarageCarList() {
        m_vtable = carListBaseVtable;
        m_tail = 0;
        m_head = 0;
    }
    ~GarageCarList() {
        m_vtable = carListVtable;
    }
    void clear() { clear__Q29gt2k_menu5pList(this); }
};
#endif

struct GarageWheelList : GarageListLinks {
    GarageWheelList() {
        m_vtable = wheelListBaseVtable;
        m_tail = 0;
        m_head = 0;
    }
    ~GarageWheelList() {
        m_vtable = wheelListVtable;
    }
    void clear() { clear__Q29gt2k_menu5pList(this); }
};

struct GarageSessionState {
    char modeName[0x40];
    int modeIndex;
    char raceName[0x80];
    int nextMode;
    int raceMode;
    int arcadeMode;
    int firstCarSource;
    int secondCarSource;
    SessionCarCell carA;
    unsigned char carATail[0x308 - 0x2d8];
    SessionCarCell carB;
    unsigned char carBTail[0x538 - 0x508];
    void *currentCar;
    void *currentCarBody;
    int primaryBattleCar;
    int secondaryBattleCar;
    char focusedWheelCode[0x40];
    int buyColor;
    int focusedGarageCar;
    int focusedWheel;
    NamedValue namedValue;
    int focusedPart;
    int arcadeChoiceMode;
    int arcadeChoiceLevel;
    int arcadeChoiceCourse;
    int arcadeChoiceClass;
    int arcadeChoiceCar;
    int gameCardPort;
    int replayCardPort;
    int ghostCardPort;
    GarageStatusCopy statusCopies[8];
    int demoLastCategory;
    int demoRepeats;

    GarageSessionState();
    void reset();
};

struct GarageCarSlot {
    void *m_next;
    void *m_prev;
    void *m_vtable;
    unsigned char data[0x230 - 0x0c];
    GarageCarSlot() __asm__("__14SessionCarCell");
    ~GarageCarSlot() { destroyCellSlot(this); }
};

struct GarageWheelSlot {
    void *m_next;
    void *m_prev;
    void *m_vtable;
    unsigned char data[0x50 - 0x0c];
    GarageWheelSlot() __asm__("initializeWheelCell");
    ~GarageWheelSlot() { destroyCellSlot(this); }
};

namespace gt2k_game {

class GameStatusObj : public Serialize::Base {
public:
    int basePad;
    int initialized;
    int days;
    int starts;
    int finishes;
    long long money;
    long long totalPrize;
    int wins;
    int podiums;
    int currentCar;
    int currentWheel;
    int carCount;
    int wheelCount;
    int inventoryReserved;
    int arcadeCourseLevel;
    int slots[12];
    unsigned char playerName[64];
    int trophies;
    int playedShortEnding;
    int playedLongEnding;
    int prizeCars;
    int firstFlags;
    int secondFlags;
#if !GT3_LOCALIZED_TEXT
    int flags[26];
#else
    int language;
    int languageFlag;
    int flags[24];
#endif
    GarageCarSlot cars[200];
    GarageCarList carList;
    GarageWheelSlot wheels[200];
    GarageWheelList wheelList;
    LicenseRecords licenses;
    CourseRanks courseRanks;
    CourseBests courseBests;
    EventTimeSet eventTimes;
    TrialRecordSet trialRecords;
    TimeAttackRecordSet timeAttacks;
    MachineTestRecordSet machineTests;
    EntryFlags entryFlags;
    RecordEntryArray recordEntries;
    GarageStatusCopy statusCopy;
    unsigned char sessionAlignment[8];
    GarageSessionState session;

    GameStatusObj();
    virtual Serialize::ClassInfo *getClassInfo();
    virtual ~GameStatusObj();
    virtual int getDataSize();
    virtual int getMajorVer();
    virtual int getMinorVer();
    virtual const void *unpackData(const void *buf, void *dst);
    virtual void *packData(void *buf);
    virtual void getMeta(void *out);
    void init();
};

}

#endif
