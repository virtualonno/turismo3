#ifndef GT3_CORE_RACE_SPLIT_BATTLE_INFO_H
#define GT3_CORE_RACE_SPLIT_BATTLE_INFO_H

#include "core/race/link_battle_info.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

/* The race two players drive on one split screen. */
class RaceSplitBattleInformation : public RaceBattleInformationT<2> {
public:
    RaceSplitBattleInformation();
#ifdef GT3_EMIT_RACE_SPLIT_BATTLE_RTTI
    virtual ~RaceSplitBattleInformation() {}
#else
    virtual ~RaceSplitBattleInformation();
    virtual void initializeGrid(RaceOrganization *organization) const;
#endif
};

#ifdef GT3_EMIT_RACE_SPLIT_BATTLE_RTTI
#ifdef __GNUG__
#pragma interface
#endif
extern "C" int copyCarEquipmentState(...) __asm__("copyEquipment__FP17CarEquipmentStatePC17CarEquipmentState");
inline void copyLinkBattleEntryEquipment(unsigned int param_0, unsigned long param_1, unsigned int param_2) {
    copyCarEquipmentState((unsigned long)(int)((param_2 << 9) + param_0 + 112), (unsigned long)param_1);
}
#endif

#ifndef GT3_EMIT_RACE_SPLIT_BATTLE_RTTI
namespace gt2k_menu {

void releaseRaceSubsystems();

// Ends a race: its entries go, and the memory it borrowed returns to the menus.
template <class Organization>
static inline void leaveRace(Organization *organization) {
    delete organization;
    releaseRaceSubsystems();
}

struct SplitOrganization {
    int settings[6];
    int state[4];
    unsigned int course;
    char raceData[2240 - 44];
    virtual ~SplitOrganization();
};

struct SplitBattleRace {
    void *dispatch;
    SplitOrganization *organization;
    char raceState[GT3_SPLIT_BATTLE_RACE_STATE_SIZE - 8];
    SplitBattleRace() __asm__("__15RaceSplitBattle");
    ~SplitBattleRace();
#if GT3_RACE_RETRY_PARAMETER
    void run(int mode, int allowRetry = 1) __asm__("runRaceWithRetry__FPvii");
#else
    // Japan's runner takes only the mode, so the race calls it directly.
    void run(int mode) __asm__("runDemoRace__FPvi");
#endif
};

} // namespace gt2k_menu
#endif

#endif
