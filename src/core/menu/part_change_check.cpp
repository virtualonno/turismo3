#define GT3_EMIT_GARAGE_CAR_VTABLES
#include "core/menu/operator_base.h"
#include "core/garage/garage_car.h"
#include "core/garage/garage_car_base_info.h"
#include "core/garage/garage_car_cell.h"
#include "core/menu/menu_entry.h"
#include "core/menu/object_layouts.h"
#include "core/menu/records_menu_arg.h"
#include "core/system/iop_load_module.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/garage/reguration_result.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/setting_control_type.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_cell_type.h"

// The garage unit that owns the constructor binds it under its session cell name.
__asm__("__9GarageCar = __14SessionCarCell");

extern "C" {
void *getGameStatus__9gt2k_gamev();
int isRaceTypeNine__FPCc(const char *name);
}

struct GarageCarEntry;
GarageCarEntry *copyCarEntry(GarageCarEntry *dest, const GarageCarEntry *src);
void installCarPart(void *equipment, int part);
int selectedPartId(void *name);
int applyTuningSettings(char *car);
void playMenuSe(int soundId);

struct RaceStatusState {
    unsigned char pad00[0x44];
    char eventName[0x540 - 0x44];
    int active;
};

struct RaceStatusHolder {
    unsigned char pad00[0x307c8];
    RaceStatusState race;
};

const char *checkDirtTireOnly();

namespace gt2k_menu {

struct TuningSession {
    char settings[0x540];
    GarageCarEntry *car;
};

static inline TuningSession *tuningSession() {
    return reinterpret_cast<TuningSession *>(reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x307c8);
}

// Tries the selected part on a copy of the current car and names the page that refuses it.
const char *checkPartChange(void *, char *item) {
    const GarageCarEntry *car = tuningSession()->car;
    if (!car)
        return 0;
    int part = selectedPartId(item + 192);
    GarageCar trial;
    copyCarEntry(reinterpret_cast<GarageCarEntry *>(&trial), car);
    installCarPart(static_cast<CarInformation *>(&trial), part);
    if (!applyTuningSettings(reinterpret_cast<char *>(&trial))) {
        playMenuSe(4);
        return "not_to_change";
    }
    return 0;
}

} // namespace gt2k_menu

const char *checkDirtTireOnly() {
    RaceStatusState *race = &static_cast<RaceStatusHolder *>(getGameStatus__9gt2k_gamev())->race;
    if (race->active == 0) {
        return 0;
    }
    RaceStatusState *race2 = &static_cast<RaceStatusHolder *>(getGameStatus__9gt2k_gamev())->race;
    if (strcmp(race2->eventName, "") == 0) {
        return 0;
    }
    if (isRaceTypeNine__FPCc(race2->eventName) != 0) {
        playMenuSe(4);
        return "dirt_tire_only";
    }
    return 0;
}

namespace gt2k_menu {

MenuEntry_8 g_settingCallbacks[75] = {
    MenuEntry_8("chg/change_tir_front", (void *)checkDirtTireOnly),
    MenuEntry_8("chg/change_tir_rear", (void *)checkDirtTireOnly),
    MenuEntry_8("set_ayc_off", (void *)checkPartChange),
    MenuEntry_8("set_ayc_on", (void *)checkPartChange),
    MenuEntry_8("set_brc_off", (void *)checkPartChange),
    MenuEntry_8("set_brc_on", (void *)checkPartChange),
    MenuEntry_8("set_brk_normal", (void *)checkPartChange),
    MenuEntry_8("set_brk_racing", (void *)checkPartChange),
    MenuEntry_8("set_clt_big", (void *)checkPartChange),
    MenuEntry_8("set_clt_normal", (void *)checkPartChange),
    MenuEntry_8("set_clt_triple", (void *)checkPartChange),
    MenuEntry_8("set_clt_twin", (void *)checkPartChange),
    MenuEntry_8("set_coo_1", (void *)checkPartChange),
    MenuEntry_8("set_coo_2", (void *)checkPartChange),
    MenuEntry_8("set_coo_normal", (void *)checkPartChange),
    MenuEntry_8("set_cpu_off", (void *)checkPartChange),
    MenuEntry_8("set_cpu_on", (void *)checkPartChange),
    MenuEntry_8("set_fly_crmo", (void *)checkPartChange),
    MenuEntry_8("set_fly_light", (void *)checkPartChange),
    MenuEntry_8("set_fly_light_crmo", (void *)checkPartChange),
    MenuEntry_8("set_fly_normal", (void *)checkPartChange),
    MenuEntry_8("set_lsd_15way", (void *)checkPartChange),
    MenuEntry_8("set_lsd_1way", (void *)checkPartChange),
    MenuEntry_8("set_lsd_2way", (void *)checkPartChange),
    MenuEntry_8("set_lsd_normal", (void *)checkPartChange),
    MenuEntry_8("set_lsd_variable", (void *)checkPartChange),
    MenuEntry_8("set_msn_close", (void *)checkPartChange),
    MenuEntry_8("set_msn_normal", (void *)checkPartChange),
    MenuEntry_8("set_msn_super_close", (void *)checkPartChange),
    MenuEntry_8("set_msn_variable", (void *)checkPartChange),
    MenuEntry_8("set_muf_normal", (void *)checkPartChange),
    MenuEntry_8("set_muf_racing", (void *)checkPartChange),
    MenuEntry_8("set_muf_semi_racing", (void *)checkPartChange),
    MenuEntry_8("set_muf_sports", (void *)checkPartChange),
    MenuEntry_8("set_nat_off", (void *)checkPartChange),
    MenuEntry_8("set_nat_stage1", (void *)checkPartChange),
    MenuEntry_8("set_nat_stage2", (void *)checkPartChange),
    MenuEntry_8("set_nat_stage3", (void *)checkPartChange),
    MenuEntry_8("set_shf_normal", (void *)checkPartChange),
    MenuEntry_8("set_shf_propeller", (void *)checkPartChange),
    MenuEntry_8("set_sms_off", (void *)checkPartChange),
    MenuEntry_8("set_sms_on", (void *)checkPartChange),
    MenuEntry_8("set_sus_normal", (void *)checkPartChange),
    MenuEntry_8("set_sus_racing", (void *)checkPartChange),
    MenuEntry_8("set_sus_semi_racing", (void *)checkPartChange),
    MenuEntry_8("set_sus_sports", (void *)checkPartChange),
    MenuEntry_8("set_tcs_off", (void *)checkPartChange),
    MenuEntry_8("set_tcs_on", (void *)checkPartChange),
    MenuEntry_8("set_tir_f_control", (void *)checkPartChange),
    MenuEntry_8("set_tir_f_normal", (void *)checkPartChange),
    MenuEntry_8("set_tir_f_racing_h", (void *)checkPartChange),
    MenuEntry_8("set_tir_f_racing_m", (void *)checkPartChange),
    MenuEntry_8("set_tir_f_racing_mh", (void *)checkPartChange),
    MenuEntry_8("set_tir_f_racing_ms", (void *)checkPartChange),
    MenuEntry_8("set_tir_f_racing_s", (void *)checkPartChange),
    MenuEntry_8("set_tir_f_racing_sh", (void *)checkPartChange),
    MenuEntry_8("set_tir_f_racing_ss", (void *)checkPartChange),
    MenuEntry_8("set_tir_f_sports", (void *)checkPartChange),
    MenuEntry_8("set_tir_r_control", (void *)checkPartChange),
    MenuEntry_8("set_tir_r_normal", (void *)checkPartChange),
    MenuEntry_8("set_tir_r_racing_h", (void *)checkPartChange),
    MenuEntry_8("set_tir_r_racing_m", (void *)checkPartChange),
    MenuEntry_8("set_tir_r_racing_mh", (void *)checkPartChange),
    MenuEntry_8("set_tir_r_racing_ms", (void *)checkPartChange),
    MenuEntry_8("set_tir_r_racing_s", (void *)checkPartChange),
    MenuEntry_8("set_tir_r_racing_sh", (void *)checkPartChange),
    MenuEntry_8("set_tir_r_racing_ss", (void *)checkPartChange),
    MenuEntry_8("set_tir_r_sports", (void *)checkPartChange),
    MenuEntry_8("set_tur_off", (void *)checkPartChange),
    MenuEntry_8("set_tur_stage1", (void *)checkPartChange),
    MenuEntry_8("set_tur_stage2", (void *)checkPartChange),
    MenuEntry_8("set_tur_stage3", (void *)checkPartChange),
    MenuEntry_8("set_tur_stage4", (void *)checkPartChange),
    MenuEntry_8("set_vcd_off", (void *)checkPartChange),
    MenuEntry_8("set_vcd_on", (void *)checkPartChange),
};

int g_settingCallbackCount = 75;

} // namespace gt2k_menu
