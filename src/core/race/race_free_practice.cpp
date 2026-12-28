#include <new>
#include "core/race/race_mode_layout.h"
#include "core/race/race_mode_registry.h"
#include "core/race/race_mode_slots.h"
#include "race_allocation.h"
#include "race_modes.h"
#include "core/menu/operator_base.h"
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena.h"
extern UnitArena<64> raceModelArena;
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"
#include "core/race/replay_pause.h"
#include "core/hud/race_message_clear.h"
#include "core/system/rtti_runtime.h"

extern void race_single_player_dtor(void *racePtr, int flags);
extern void race_single_player_init(void *object, int playback);
extern void race_basic_set_pause_obj(void *object, unsigned char *screen);
extern void updateRecordOverlay(void *overlay, void *org);

extern "C" {
void race_basic_set_display_layout__FPv(void *, const char *);
void *raceSinglePlayerTypeInfo() __asm__("__tf16RaceSinglePlayer");
extern int raceSinglePlayerTypeInfoObj[3] __asm__("__ti16RaceSinglePlayer");
}

extern const VirtualSlot FreePracticeModeDispatch[];

DEFINE_RACE_ALLOCATION(RaceFreePractice)

const char *RaceFreePractice::className() {
    return "RaceFreePractice";
}

RaceFreePractice *RaceFreePractice::create() {
    return new RaceFreePractice();
}

RaceFreePractice *RaceFreePractice::construct(void *memory) {
    return ::new (memory) RaceFreePractice();
}

RaceFreePractice::RaceFreePractice() : grid(dispatch = reinterpret_cast<const unsigned int *>(FreePracticeModeDispatch)) {
    race_basic_set_display_layout__FPv(this, "RACE_MODE_FREE_PRACTICE");
    conductor = &dynamics;
}

void race_free_practice_dtor(void *racePtr, int flags) {
    unsigned char *r = (unsigned char *)racePtr;
    *reinterpret_cast<const VirtualSlot **>(r) = FreePracticeModeDispatch;
    reinterpret_cast<ReplayPause *>(r + practiceReplayOffset)->ReplayPause::~ReplayPause();
    reinterpret_cast<RacePause *>(r + practicePauseOffset)->RacePause::~RacePause();
    race_single_player_dtor(r, 0);
    if (flags & 1)
        RaceFreePractice::operator delete(r, practiceModeSize);
}

struct FreePracticeHeader {
    const VirtualSlot *dispatch;
    RaceOrganization *organization;
};

void race_free_practice_init(void *racePtr, int mode) {
    unsigned char *r = (unsigned char *)racePtr;
    race_single_player_init(r, mode);
    if (mode != 1) {
        race_basic_set_pause_obj(r, r + practicePauseOffset);
    } else {
        unsigned char *p2 = r + practiceReplayOffset;
        reinterpret_cast<ReplayPause *>(p2)->attach(reinterpret_cast<FreePracticeHeader *>(r)->organization);
        race_basic_set_pause_obj(r, p2);
    }
}

static inline void attachFreePracticeOverlay(unsigned char *display, void *overlay) {
    *reinterpret_cast<void **>(display + 28) = overlay;
}

void race_free_practice_setup_entries(void *racePtr) {
    unsigned char *r = (unsigned char *)racePtr;
    unsigned char *e = r + sizeof(RaceSinglePlayer);
    updateRecordOverlay(e, reinterpret_cast<FreePracticeHeader *>(r)->organization);
    attachFreePracticeOverlay(r + sizeof(RaceBasic), e);
}

REGISTER_RACE_MODE(RaceFreePractice)

__asm__(".comm __ti16RaceFreePractice,12,8");

extern "C" {
extern int raceFreePracticeTypeInfoObj[3] __asm__("__ti16RaceFreePractice");
}

struct RaceFreePracticeRtti {
    static void *typeInfo() __asm__("__tf16RaceFreePractice");
};

#define slot___tf16RaceFreePractice reinterpret_cast<void (*)()>(RaceFreePracticeRtti::typeInfo)
extern const VirtualSlot FreePracticeModeDispatch[] = {
    RACE_SINGLE_PLAYER_DISPATCH_SLOTS(
        __tf16RaceFreePractice,
        race_free_practice_dtor__FPvi,
        race_free_practice_init__FPvi,
        className__16RaceFreePractice,
        race_free_practice_setup_entries__FPv
    ),
};
#undef slot___tf16RaceFreePractice

inline void *RaceFreePracticeRtti::typeInfo() {
    if (!raceFreePracticeTypeInfoObj[0]) {
        raceSinglePlayerTypeInfo();
        __rtti_si(raceFreePracticeTypeInfoObj, "16RaceFreePractice", raceSinglePlayerTypeInfoObj);
    }
    return raceFreePracticeTypeInfoObj;
}
