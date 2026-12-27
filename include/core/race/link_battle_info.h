#ifndef GT3_CORE_RACE_LINK_BATTLE_INFO_H
#define GT3_CORE_RACE_LINK_BATTLE_INFO_H

#include "core/race/race_entry.h"
#include "game/RaceInformation.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

struct LinkRace;
struct LinkGridEntry;

struct CarEquipmentState;
CarEquipmentState *copyEquipment(CarEquipmentState *dest, const CarEquipmentState *source);

struct BattleDriverCar : EntryCarSpec {
    void select(unsigned long id) { setCarId(id); }
    void setSelected(int value) { selected = static_cast<EntrySelection>(value); }
};

/* One human driver's choices for a battle race. */
struct RaceBattleDriver {
    unsigned long carId;
    int colorIndex;
    int options[3];
    BattleDriverCar car;

    void setCarId(unsigned long id) { carId = id; }
    void setCar(const EntryCarSpec *spec) {
        copyEquipment(reinterpret_cast<CarEquipmentState *>(&car), reinterpret_cast<const CarEquipmentState *>(spec));
    }
    void setColorIndex(int index) { colorIndex = index; }
    void setFirstOption(int value) { options[0] = value; }
    void setSecondOption(int value) { options[1] = value; }
    void setThirdOption(int value) { options[2] = value; }
};

template <int Players>
class RaceBattleInformationT : public RaceInformation {
public:
    RaceBattleDriver drivers[Players];
    int opponents[Players];
    int opponentCount;

#ifdef GT3_EMIT_RACE_LINK_BATTLE_RTTI
    virtual void destroySlot(int flags);
#elif defined(GT3_EMIT_RACE_BATTLE_RTTI) || defined(GT3_EMIT_RACE_SPLIT_BATTLE_RTTI)
    virtual ~RaceBattleInformationT() {}
#endif
    void selectCar(unsigned long id, int player);
    void setCar(int player, const EntryCarSpec *spec) { drivers[player].setCar(spec); }
    void setColorIndex(int player, int index) { drivers[player].setColorIndex(index); }
    void setFirstOption(int player, int value) { drivers[player].setFirstOption(value); }
    void setSecondOption(int player, int value) { drivers[player].setSecondOption(value); }
    void setThirdOption(int player, int value) { drivers[player].setThirdOption(value); }
};

template <int Players>
void RaceBattleInformationT<Players>::selectCar(unsigned long id, int player) {
    drivers[player].setCarId(id);
    drivers[player].car.select(id);
    drivers[player].car.setSelected(1);
}

#if defined(__GNUG__) && !defined(GT3_EMIT_RACE_BATTLE_RTTI) && !defined(GT3_EMIT_RACE_SPLIT_BATTLE_RTTI) && !defined(GT3_EMIT_RACE_LINK_BATTLE_RTTI)
extern template class RaceBattleInformationT<2>;
extern template class RaceBattleInformationT<8>;
#endif

#ifdef GT3_EMIT_RACE_BATTLE_RTTI
template <int Players>
class RaceBattleT : public RaceBase {
public:
    virtual ~RaceBattleT() {}
};

#ifdef GT3_EMIT_RACE_BATTLE_8_FIRST
enum {
    RaceBattleInfo8Rtti = sizeof(RaceBattleInformationT<8>),
    RaceBattle8Rtti = sizeof(RaceBattleT<8>),
    RaceBattleInfo2Rtti = sizeof(RaceBattleInformationT<2>),
    RaceBattle2Rtti = sizeof(RaceBattleT<2>),
};
#else
enum {
    RaceBattleInfo2Rtti = sizeof(RaceBattleInformationT<2>),
    RaceBattle2Rtti = sizeof(RaceBattleT<2>),
};
#endif
#endif

#ifdef GT3_EMIT_RACE_LINK_BATTLE_RTTI
template <>
class RaceBattleInformationT<8> : public RaceInformation {
public:
    RaceBattleDriver drivers[8];
    int opponents[8];
    int opponentCount;

    virtual void destroySlot(int flags) __asm__("destroyEightPlayerInfo__FP14RaceInfoHeaderi");
};
#endif

#ifndef GT3_EMIT_RACE_SPLIT_BATTLE_RTTI
/* The eight-player race that consoles joined by i.LINK run together. */
struct LinkBattleInfo : RaceBattleInformationT<8> {
    unsigned long courseId;

    LinkBattleInfo();
#ifdef GT3_EMIT_RACE_LINK_BATTLE_RTTI
    virtual ~LinkBattleInfo();
    void prepareOpponents(LinkRace *race, int *opponents, int count) {
        choosePresets(race, opponents, count);
    }
#else
    virtual ~LinkBattleInfo();
    virtual void slot3();
    virtual void slot4();
    virtual void slot5();
    virtual void slot6();
    virtual void slot7();
    virtual void slot8();
    virtual void slot9();
    virtual void slot10();
    virtual void slot11();
    virtual void slot12();
    virtual void prepareOpponents(LinkRace *, int *, int);
#endif
#ifndef GT3_EMIT_RACE_LINK_BATTLE_RTTI
    void prepareEntry(LinkGridEntry *entry);
#endif
    void prepareGrid(LinkRace *);
};
#endif

#ifdef GT3_EMIT_RACE_LINK_BATTLE_RTTI
class RaceLinkBattleInformation : public RaceBattleInformationT<8> {
public:
    virtual void destroySlot(int flags) __asm__("destroyLinkBattleInfo__FP14RaceInfoHeaderi");
    virtual unsigned long resolvedEventId() __asm__("linkBattleResolvedEventId__FUi");
    virtual void setOverrideId(unsigned long) __asm__("setLinkBattleCategory__FPvUl");
    virtual void *query4() const __asm__("createLinkBattleEntries__Fv");
    virtual void prepareEntry(LinkGridEntry *entry);
    virtual void initializeGrid(RaceOrganization *) const __asm__("prepareGrid__14LinkBattleInfoP8LinkRace");
};
#endif

void runDemoRace(void *race, int mode);
void runRaceWithRetry(void *race, int mode, int fade);

namespace gt2k_menu {

struct LinkOrganization {
    char state[88];
    int countdown;
    char raceData[2240 - 92];
    virtual ~LinkOrganization();
};

struct LinkBattleRace {
    void *dispatch;
    LinkOrganization *organization;
    char raceState[GT3_LINK_BATTLE_RACE_STATE_SIZE - 8];
    LinkBattleRace() __asm__("__14RaceLinkBattle");
    ~LinkBattleRace();
    void run() {
#if GT3_RACE_RETRY_PARAMETER
        runRaceWithRetry(this, 0, 1);
#else
        runDemoRace(this, 0);
#endif
    }
};

} // namespace gt2k_menu

#endif
