#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/garage/tuning_garage.h"
#include "core/menu/garage_car_sync.h"
#include "core/menu/page_action.h"

GarageCarEntry *copyCarEntry(GarageCarEntry *dst, const GarageCarEntry *src);
void installCarPart(void *equipment, int part);
int selectedPartId(void *eventName);
void playMenuSe(int soundId);

namespace gt2k_menu {

extern int g_garageCarDirty;

void saveToGarage(SettingControl *page) {
    GarageCarEntry *entry = getSession()->settingCar;
    if (entry != 0) {
        copyCarEntry(entry, reinterpret_cast<const GarageCarEntry *>(&page->car));
        page->saved = 1;
    }
    g_garageCarDirty = 1;
}

void loadFromGarage(SettingControl *page) {
    const GarageCarEntry *entry = getSession()->settingCar;
    if (entry != 0) {
        copyCarEntry(reinterpret_cast<GarageCarEntry *>(&page->car), entry);
    }
}

void installPart(SettingControl *page, char *command) {
    GarageCarEntry *entry = getSession()->settingCar;
    if (!entry) return;
    unsigned char *car = reinterpret_cast<unsigned char *>(&page->car);
    int part = selectedPartId(command + 192); // its event name, after three labels
    CarInformationFlags *spec = reinterpret_cast<CarInformationFlags *>(car + 16);
    if (spec->test(part)) {
        installCarPart(spec, part);
        copyCarEntry(entry, reinterpret_cast<const GarageCarEntry *>(car));
        page->saved = 1;
        playMenuSe(7);
    } else {
        playMenuSe(4);
    }
}

void requestLoad(SettingControl *page) {
    page->step = 1;
}

void requestSave(SettingControl *page) {
    page->step = 2;
}

PageAction g_settingActions[77] = {
    PageAction("commit_slider", saveToGarage),
    PageAction("go_load", requestLoad),
    PageAction("go_save", requestSave),
    PageAction("retrieve_slider", loadFromGarage),
    PageAction("set_asm_off", installPart),
    PageAction("set_asm_on", installPart),
    PageAction("set_ayc_off", installPart),
    PageAction("set_ayc_on", installPart),
    PageAction("set_brc_off", installPart),
    PageAction("set_brc_on", installPart),
    PageAction("set_brk_normal", installPart),
    PageAction("set_brk_racing", installPart),
    PageAction("set_clt_big", installPart),
    PageAction("set_clt_normal", installPart),
    PageAction("set_clt_triple", installPart),
    PageAction("set_clt_twin", installPart),
    PageAction("set_coo_1", installPart),
    PageAction("set_coo_2", installPart),
    PageAction("set_coo_normal", installPart),
    PageAction("set_cpu_off", installPart),
    PageAction("set_cpu_on", installPart),
    PageAction("set_fly_crmo", installPart),
    PageAction("set_fly_light", installPart),
    PageAction("set_fly_light_crmo", installPart),
    PageAction("set_fly_normal", installPart),
    PageAction("set_lsd_15way", installPart),
    PageAction("set_lsd_1way", installPart),
    PageAction("set_lsd_2way", installPart),
    PageAction("set_lsd_normal", installPart),
    PageAction("set_lsd_variable", installPart),
    PageAction("set_msn_close", installPart),
    PageAction("set_msn_normal", installPart),
    PageAction("set_msn_super_close", installPart),
    PageAction("set_msn_variable", installPart),
    PageAction("set_muf_normal", installPart),
    PageAction("set_muf_racing", installPart),
    PageAction("set_muf_semi_racing", installPart),
    PageAction("set_muf_sports", installPart),
    PageAction("set_nat_off", installPart),
    PageAction("set_nat_stage1", installPart),
    PageAction("set_nat_stage2", installPart),
    PageAction("set_nat_stage3", installPart),
    PageAction("set_shf_normal", installPart),
    PageAction("set_shf_propeller", installPart),
    PageAction("set_sus_normal", installPart),
    PageAction("set_sus_racing", installPart),
    PageAction("set_sus_semi_racing", installPart),
    PageAction("set_sus_sports", installPart),
    PageAction("set_tcs_off", installPart),
    PageAction("set_tcs_on", installPart),
    PageAction("set_tir_f_control", installPart),
    PageAction("set_tir_f_normal", installPart),
    PageAction("set_tir_f_racing_h", installPart),
    PageAction("set_tir_f_racing_m", installPart),
    PageAction("set_tir_f_racing_mh", installPart),
    PageAction("set_tir_f_racing_ms", installPart),
    PageAction("set_tir_f_racing_s", installPart),
    PageAction("set_tir_f_racing_sh", installPart),
    PageAction("set_tir_f_racing_ss", installPart),
    PageAction("set_tir_f_sports", installPart),
    PageAction("set_tir_r_control", installPart),
    PageAction("set_tir_r_normal", installPart),
    PageAction("set_tir_r_racing_h", installPart),
    PageAction("set_tir_r_racing_m", installPart),
    PageAction("set_tir_r_racing_mh", installPart),
    PageAction("set_tir_r_racing_ms", installPart),
    PageAction("set_tir_r_racing_s", installPart),
    PageAction("set_tir_r_racing_sh", installPart),
    PageAction("set_tir_r_racing_ss", installPart),
    PageAction("set_tir_r_sports", installPart),
    PageAction("set_tur_off", installPart),
    PageAction("set_tur_stage1", installPart),
    PageAction("set_tur_stage2", installPart),
    PageAction("set_tur_stage3", installPart),
    PageAction("set_tur_stage4", installPart),
    PageAction("set_vcd_off", installPart),
    PageAction("set_vcd_on", installPart),
};

int g_settingActionCount = 77;

} // namespace gt2k_menu
