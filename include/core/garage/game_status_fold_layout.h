#ifndef CORE_GARAGE_GAME_STATUS_FOLD_LAYOUT_H
#define CORE_GARAGE_GAME_STATUS_FOLD_LAYOUT_H

#include "core/garage/status_slots.h"
#include "core/race/saved_garage.h"

struct GarageWithWheelPool : SavedGarage {
    WheelEntry *freeWheel() {
        WheelEntry *wheel = 0;
        for (int i = 0; i < 200; ++i) {
            if (!wheelPool[i].inUse()) {
                wheel = &wheelPool[i];
                break;
            }
        }
        return wheel;
    }
};

struct GarageWithSession : SavedGarage {
    int reserved[2];
    StatusSlots session;
};

struct GarageTotals : SavedGarage {};

struct GarageListHeaderLayout {
    void *head;
    void *tail;
    char *vtable;
};
typedef GarageListHeaderLayout GarageListHeader;

#if GT3_GARAGE_RANDOM_STREAM
struct GarageRandomRecordLayout {
    unsigned char reserved[0xd4];
    unsigned seed;
};
typedef GarageRandomRecordLayout GarageRandomRecord;
#endif

struct StatusTotals : SavedGarage {
    void enableSecond(unsigned flags);
    void enableFirst(unsigned flags);
    int hasSelection() const;
    void addSecond(int amount);
    void addFirst(int amount);
};

struct StatusChoices : SavedGarage {
    int available(int index) const;
};

namespace gt2k_game {
struct GameStatusAllocation {
    unsigned char data[0x35210];
    GameStatusAllocation() __asm__("__Q29gt2k_game13GameStatusObj");
};
}

#endif
