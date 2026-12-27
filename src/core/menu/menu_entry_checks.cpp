#include "core/garage/car_information_flags.h"
#include "core/garage/record_data.h"
#include "core/menu/object_layouts.h"
#include "core/menu/page_action.h"
#include "core/menu/result_text.h"
#include "core/race/race_database.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/garage/reguration_result_value.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"

RegurationResult checkRegulations(unsigned long key, void *parts);

struct TuningGarage;

struct SelectedCarState {
    unsigned char pad00[0x538];
    unsigned char *selectedCar;
    unsigned char pad53c[0x58c - 0x53c];
    unsigned int selectedGarageIdx;
};

struct GameStatusView {
    unsigned char pad00[0x18];
    long long money;
    unsigned char pad20[0x1f550 - 0x20];
    unsigned char licenseState[0x307c8 - 0x1f550];
    unsigned char menu[1];
};

struct RaceCodeStatusView {
    unsigned char pad00[0x3080c];
    char raceCode[1];
};

namespace gt2k_game {
extern GameStatusView *getGameStatus();
}

static inline SelectedCarState *getMenuState(GameStatusView *s) {
    return reinterpret_cast<SelectedCarState *>(s->menu);
}

extern "C" int strcmp(const char *a, const char *b);

extern void playMenuSe(int soundId);
extern unsigned char *savedGarageSelectedCar(unsigned int status);
extern int savedGarageCarCount(unsigned int garage);
extern int hasGarageWheel(void *status, const char *name);
extern void rideGarageCar(TuningGarage *garage, unsigned int idx);
extern int lookupServicePrice(CourseDatabase *db, const char *name);
class LicenseRecords {
public:
    int complete(int group, int skipLast) const;
};
extern int equipmentCarFlags(const void *parts);
extern int getCarPrice(void *spec);
extern int lookupPartIdByName(const char *name);
extern int raceCategoryType(RaceDatabaseView *db, unsigned long key);

extern int passesRegulations(const int *results);

struct LicenseReqEntry {
    const char *name;
    int id;
    const char *msg;
};

struct LicenseExamEntry {
    const char *code;
    int id;
    const char *unused;
};

const char *checkDealerBuyCar() {
    unsigned char *car = getMenuState(gt2k_game::getGameStatus())->selectedCar;
    long long money = gt2k_game::getGameStatus()->money;
    void *eq = car + 0x10;
    if (equipmentCarFlags(eq) & 1) {
        playMenuSe(4);
        return "00cmn/not_for_buy";
    }
    if (money < getCarPrice(eq)) {
        playMenuSe(4);
        return "00cmn/no_money";
    }
    if (savedGarageCarCount(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus())) >= 200) {
        playMenuSe(4);
        return "00cmn/max_car";
    }
    return 0;
}

const char *checkGarageBuyCar() {
    unsigned char *car = getMenuState(gt2k_game::getGameStatus())->selectedCar;
    long long money = gt2k_game::getGameStatus()->money;
    void *eq = car + 0x10;
    if ((equipmentCarFlags(eq) >> 1) & 1) {
        playMenuSe(4);
        return "00cmn/not_for_buy";
    }
    if (money < getCarPrice(eq)) {
        playMenuSe(4);
        return "00cmn/no_money";
    }
    if (savedGarageCarCount(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus())) >= 200) {
        playMenuSe(4);
        return "00cmn/max_car";
    }
    return 0;
}

const char *checkGarageSellCar() {
    unsigned char *car = getMenuState(gt2k_game::getGameStatus())->selectedCar;
    if ((equipmentCarFlags(car + 0x10) >> 1) & 1) {
        playMenuSe(4);
        return "00cmn/not_for_sell";
    }
    return 0;
}

const char *checkRideCar() {
    if (!savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()))) {
        playMenuSe(4);
        return "00cmn/ride_car";
    }
    return 0;
}

const char *checkArcadeWheelChange() {
    unsigned char *car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    if (!car) {
        playMenuSe(4);
        return "00cmn/ride_car";
    }
    if ((equipmentCarFlags(car + 0x10) >> 2) & 1) {
        playMenuSe(4);
        return "00cmn/not_for_change_wheel";
    }
    return 0;
}

const char *checkGarageWheelChange() {
    unsigned char *car = getMenuState(gt2k_game::getGameStatus())->selectedCar;
    if ((equipmentCarFlags(car + 0x10) >> 2) & 1) {
        playMenuSe(4);
        return "00cmn/not_for_change_wheel";
    }
    return 0;
}

const char *checkBuyPart(const char *, const char *partName) {
    unsigned char *car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    if (!car) {
        playMenuSe(4);
        return "00cmn/ride_car";
    }
    int partId = lookupPartIdByName(partName);
    unsigned char *eq = car + 0x10;
    if (reinterpret_cast<const CarInformationFlags *>(eq)->test(partId)) {
        playMenuSe(4);
        return "ts/already_you_have";
    }
    if (!reinterpret_cast<const CarParts *>(eq)->hasPart(partId)) {
        playMenuSe(4);
        return "ts/not_exist";
    }
    int price = reinterpret_cast<const CarParts *>(eq)->lookup(partId);
    if (gt2k_game::getGameStatus()->money < price) {
        playMenuSe(4);
        return "00cmn/no_money";
    }
    return 0;
}

const char *checkBuyAllTires() {
    unsigned char *car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    if (!car) {
        playMenuSe(4);
        return "00cmn/ride_car";
    }
    unsigned char *eq = car + 0x10;
    int total = 0;
    for (int i = 58; i < 65; ++i) {
        if (reinterpret_cast<const CarParts *>(eq)->hasPart(i) &&
            !reinterpret_cast<const CarInformationFlags *>(eq)->test(i)) {
            total += reinterpret_cast<const CarParts *>(eq)->lookup(i);
        }
    }
    if (total == 0) {
        playMenuSe(4);
        return "ts/already_you_have_all_tires";
    }
    if (gt2k_game::getGameStatus()->money < total) {
        playMenuSe(4);
        return "00cmn/no_money";
    }
    return 0;
}

const char *checkBuyWheel(const char *, const char *name) __asm__("checkBuyWheel__Fv");
const char *checkBuyWheel(const char *, const char *name) {
    char wheel[64];
    readMenuArgString(wheel, name);
    if (hasGarageWheel(gt2k_game::getGameStatus(), wheel)) {
        playMenuSe(4);
        return "00cmn/already_you_have";
    }
    int price = lookupServicePrice(getCourseDatabase(), "wheel");
    if (gt2k_game::getGameStatus()->money < price) {
        playMenuSe(4);
        return "00cmn/no_money";
    }
    return 0;
}

LicenseReqEntry g_licenseReq[] = {
    { "b", 0, 0 },
    { "a", 1, "lc/no_license_a" },
    { "ib", 2, "lc/no_license_ib" },
    { "ia", 3, "lc/no_license_ia" },
    { "s", 4, "lc/no_license_s" },
    { 0, -1, 0 },
};

const char *checkLicenseEntry(const char *, const char *name) {
    if (strcmp(name, "d") == 0) {
        return 0;
    }
    const char *msg = 0;
    for (int i = 0; g_licenseReq[i].name != 0; ++i) {
        if (strcmp(name, g_licenseReq[i].name) == 0) {
            msg = g_licenseReq[i].msg;
        }
    }
    for (int i = 0; g_licenseReq[i].name != 0 && strcmp(name, g_licenseReq[i].name) != 0; ++i) {
        if (!reinterpret_cast<const LicenseRecords *>(gt2k_game::getGameStatus()->licenseState)->complete(g_licenseReq[i].id, 0)) {
            if (msg) {
                playMenuSe(4);
            }
            return msg;
        }
    }
    return 0;
}

LicenseExamEntry g_licenseExam[] = {
    { "L0B0008", 0, 0 },
    { "L0A0008", 1, 0 },
    { "LIB0008", 2, 0 },
    { "LIA0008", 3, 0 },
    { "L0S0008", 4, 0 },
    { "L0R0008", 5, 0 },
    { 0, -1, 0 },
};

const char *checkGoLicense(const char *, const char *code) {
    for (int i = 0; g_licenseExam[i].code != 0; ++i) {
        if (strcmp(g_licenseExam[i].code, code) == 0) {
            if (!reinterpret_cast<const LicenseRecords *>(gt2k_game::getGameStatus()->licenseState)->complete(g_licenseExam[i].id, 1)) {
                playMenuSe(4);
                return "lc/no_last_exam";
            }
            return 0;
        }
    }
    return 0;
}


const char *checkGoRace() {
    unsigned char *car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    if (!car) {
        playMenuSe(4);
        return "00cmn/ride_car";
    }
    {
        RegurationResult res = checkRegulations(
            carDatabaseKey(reinterpret_cast<RaceCodeStatusView *>(gt2k_game::getGameStatus())->raceCode),
            car + 0x10);
        if (!passesRegulations(res.flags)) {
            playMenuSe(4);
            if (res.flags[1]) {
                return "00cmn/license_violation";
            } else {
                return "00cmn/regulation_violation";
            }
        }
    }
    return 0;
}

const char *checkGoFreeRun(const char *, const char *raceName) {
    unsigned char *car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    if (!car) {
        playMenuSe(4);
        return "00cmn/ride_car";
    }
    RaceDataBase race;
    race.select(carDatabaseKey("ATAF0001"));
    if (raceCategoryType(race.view(), carDatabaseKey(raceName)) == 2) {
        if (!reinterpret_cast<const CarInformationFlags *>(car + 0x10)->test(66)) {
            playMenuSe(4);
            return "hm/need_dirt_tire";
        }
    }
    return 0;
}

const char *checkOilChange() {
    int price = lookupServicePrice(getCourseDatabase(), "oil_change");
    if (gt2k_game::getGameStatus()->money < price) {
        playMenuSe(4);
        return "00cmn/no_money";
    }
    return 0;
}

const char *checkWashCar() {
    int price = lookupServicePrice(getCourseDatabase(), "car_wash");
    if (gt2k_game::getGameStatus()->money < price) {
        playMenuSe(4);
        return "00cmn/no_money";
    }
    return 0;
}

const char *checkRideSelectedCar() {
    if (savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()))) {
        playMenuSe(7);
        return "00cmn/cd_ride_sure";
    }
    unsigned int idx = getMenuState(gt2k_game::getGameStatus())->selectedGarageIdx;
    rideGarageCar(reinterpret_cast<TuningGarage *>(gt2k_game::getGameStatus()), idx);
    return 0;
}

namespace gt2k_menu {

extern PageAction gtmodePageActions[];

PageAction gtmodePageActions[] = {
    PageAction("00cmn/cd_buy_sure", checkDealerBuyCar),
    PageAction("00cmn/ws_buy_sure", checkBuyWheel),
    PageAction("at/at", checkRideCar),
    PageAction("at/ws/ws", checkArcadeWheelChange),
    PageAction("check_ride_car", checkRideSelectedCar),
    PageAction("go_free_run", checkGoFreeRun),
    PageAction("go_license", checkGoLicense),
    PageAction("go_machine_test", checkRideCar),
    PageAction("go_race", checkGoRace),
    PageAction("hm/hm_buy_sure", checkGarageBuyCar),
    PageAction("hm/hm_fr", checkRideCar),
    PageAction("hm/hm_sell_sure", checkGarageSellCar),
    PageAction("hm/hm_wheel", checkGarageWheelChange),
    PageAction("lc/lc_a", checkLicenseEntry),
    PageAction("lc/lc_b", checkLicenseEntry),
    PageAction("lc/lc_d", checkLicenseEntry),
    PageAction("lc/lc_ia", checkLicenseEntry),
    PageAction("lc/lc_ib", checkLicenseEntry),
    PageAction("lc/lc_s", checkLicenseEntry),
    PageAction("mt/mt", checkRideCar),
    PageAction("oil_change", checkOilChange),
    PageAction("ts/ts", checkRideCar),
    PageAction("ts/ts_bs", checkRideCar),
    PageAction("ts/ts_buy_sure1", checkBuyPart),
    PageAction("ts/ts_buy_sure2", checkBuyPart),
    PageAction("ts/ts_buy_sure3", checkBuyPart),
    PageAction("ts/ts_buy_sure4", checkBuyPart),
    PageAction("ts/ts_buy_sure5", checkBuyPart),
    PageAction("ts/ts_buy_sure_all_tire", checkBuyAllTires),
    PageAction("ts/ts_dr", checkRideCar),
    PageAction("ts/ts_eg", checkRideCar),
    PageAction("ts/ts_ot", checkRideCar),
    PageAction("ts/ts_tr", checkRideCar),
    PageAction("wash_car", checkWashCar),
};

extern const int gtmodePageActionCount = sizeof(gtmodePageActions) / sizeof(gtmodePageActions[0]);

} // namespace gt2k_menu

__asm__(".globl _GLOBAL_$I$g_licenseReq\n"
        "_GLOBAL_$I$g_licenseReq = _GLOBAL_$I$checkDealerBuyCar__Fv\n"
        ".globl _GLOBAL_$F$g_licenseReq\n"
        "_GLOBAL_$F$g_licenseReq = _GLOBAL_$F$checkDealerBuyCar__Fv\n");
