#include "core/menu/named_entry.h"
#include "core/menu/shortmenu_option_items.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_cell_type.h"
#include "core/menu/smart_index_double_range.h"

void setGarageOptionAndRestoreSelection(unsigned int param_0, unsigned int param_1);

namespace gt2k_menu {

void setWideMode(unsigned int ctx, unsigned int value) {
    ::setGarageOptionAndRestoreSelection(ctx + 0xe58, value != 0);
}

OptionMultiSpec makeWideModeItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setWideMode,
                           *reinterpret_cast<const int *>(reinterpret_cast<const unsigned char *>(state) + 0xe58));
}

// The state keeps "off" flags: choice 1 is on, and clears the flag.

void setMenuBgm(ShortmenuOptionState *state, int choice) {
    state->menuBgmOff = choice != 1;
}

OptionMultiSpec makeMenuBgmItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setMenuBgm, 1 - state->menuBgmOff);
}

void setMenuSe(ShortmenuOptionState *state, int choice) {
    state->menuSeOff = choice != 1;
}

OptionMultiSpec makeMenuSeItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setMenuSe, 1 - state->menuSeOff);
}

void setRaceBgm(ShortmenuOptionState *state, int choice) {
    state->raceBgmOff = choice != 1;
}

OptionMultiSpec makeRaceBgmItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setRaceBgm, 1 - state->raceBgmOff);
}

void setRaceSe(ShortmenuOptionState *state, int choice) {
    state->raceSeOff = choice != 1;
}

OptionMultiSpec makeRaceSeItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setRaceSe, 1 - state->raceSeOff);
}

void setReplayBgm(ShortmenuOptionState *state, int choice) {
    state->replayBgmOff = choice != 1;
}

OptionMultiSpec makeReplayBgmItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setReplayBgm, 1 - state->replayBgmOff);
}

void setReplaySe(ShortmenuOptionState *state, int choice) {
    state->replaySeOff = choice != 1;
}

OptionMultiSpec makeReplaySeItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setReplaySe, 1 - state->replaySeOff);
}

void setVibration1p(ShortmenuOptionState *state, int choice) {
    state->vibration1pOff = choice != 1;
}

OptionMultiSpec makeVibration1pItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setVibration1p, 1 - state->vibration1pOff);
}

void setVibration2p(ShortmenuOptionState *state, int choice) {
    state->vibration2pOff = choice != 1;
}

OptionMultiSpec makeVibration2pItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setVibration2p, 1 - state->vibration2pOff);
}

void setTireDamage(ShortmenuOptionState *state, int choice) {
    state->tireDamageOff = choice != 1;
}

OptionMultiSpec makeTireDamageItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setTireDamage, 1 - state->tireDamageOff);
}

void setSplitTireDamage(ShortmenuOptionState *state, int choice) {
    state->splitTireDamageOff = choice != 1;
}

OptionMultiSpec makeSplitTireDamageItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setSplitTireDamage, 1 - state->splitTireDamageOff);
}

void setSplitBoost(ShortmenuOptionState *state, int choice) {
    state->splitBoost = choice;
}

OptionMultiSpec makeSplitBoostItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setSplitBoost, state->splitBoost);
}

void setSteeringAssist1p(ShortmenuOptionState *state, int choice) {
    state->steeringAssist1p = choice;
}

OptionMultiSpec makeSteeringAssist1pItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setSteeringAssist1p, state->steeringAssist1p);
}

void setSteeringForce1p(ShortmenuOptionState *state, int choice) {
    state->steeringForce1pOff = choice != 1;
}

OptionMultiSpec makeSteeringForce1pItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setSteeringForce1p, 1 - state->steeringForce1pOff);
}

void setSteeringAssist2p(ShortmenuOptionState *state, int choice) {
    state->steeringAssist2p = choice;
}

OptionMultiSpec makeSteeringAssist2pItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setSteeringAssist2p, state->steeringAssist2p);
}

void setSteeringForce2p(ShortmenuOptionState *state, int choice) {
    state->steeringForce2pOff = choice != 1;
}

OptionMultiSpec makeSteeringForce2pItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setSteeringForce2p, 1 - state->steeringForce2pOff);
}

void setGearType(ShortmenuOptionState *state, int choice) {
    state->gearTypeOff = choice != 1;
}

OptionMultiSpec makeGearTypeItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setGearType, 1 - state->gearTypeOff);
}

void setAssistAsm(ShortmenuOptionState *state, int choice) {
    state->assistAsmOff = choice != 1;
}

OptionMultiSpec makeAssistAsmItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setAssistAsm, 1 - state->assistAsmOff);
}

void setAssistTcs(ShortmenuOptionState *state, int choice) {
    state->assistTcsOff = choice != 1;
}

OptionMultiSpec makeAssistTcsItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setAssistTcs, 1 - state->assistTcsOff);
}

void setGhostType(ShortmenuOptionState *state, int choice) {
    state->ghostTypeOff = choice != 1;
}

OptionMultiSpec makeGhostTypeItem(const ShortmenuOptionState *state) {
    return OptionMultiSpec((void *)setGhostType, 1 - state->ghostTypeOff);
}

typedef OptionMultiSpec (*OptionMultiFactory)(const ShortmenuOptionState *state);

// Multiple-choice items of the option page, looked up by name.
NamedEntry<OptionMultiFactory> g_optionLinks[21] = {
    NamedEntry<OptionMultiFactory>("multi_assist_asm", makeAssistAsmItem),
    NamedEntry<OptionMultiFactory>("multi_assist_tcs", makeAssistTcsItem),
    NamedEntry<OptionMultiFactory>("multi_cfg_steering_1p", makeWideModeItem),
    NamedEntry<OptionMultiFactory>("multi_gear_type", makeGearTypeItem),
    NamedEntry<OptionMultiFactory>("multi_ghost_type", makeGhostTypeItem),
    NamedEntry<OptionMultiFactory>("multi_menu_bgm", makeMenuBgmItem),
    NamedEntry<OptionMultiFactory>("multi_menu_se", makeMenuSeItem),
    NamedEntry<OptionMultiFactory>("multi_race_bgm", makeRaceBgmItem),
    NamedEntry<OptionMultiFactory>("multi_race_se", makeRaceSeItem),
    NamedEntry<OptionMultiFactory>("multi_replay_bgm", makeReplayBgmItem),
    NamedEntry<OptionMultiFactory>("multi_replay_se", makeReplaySeItem),
    NamedEntry<OptionMultiFactory>("multi_split_boost", makeSplitBoostItem),
    NamedEntry<OptionMultiFactory>("multi_split_tire_damage", makeSplitTireDamageItem),
    NamedEntry<OptionMultiFactory>("multi_steering_assist_1p", makeSteeringAssist1pItem),
    NamedEntry<OptionMultiFactory>("multi_steering_assist_2p", makeSteeringAssist2pItem),
    NamedEntry<OptionMultiFactory>("multi_steering_force_1p", makeSteeringForce1pItem),
    NamedEntry<OptionMultiFactory>("multi_steering_force_2p", makeSteeringForce2pItem),
    NamedEntry<OptionMultiFactory>("multi_tire_damage", makeTireDamageItem),
    NamedEntry<OptionMultiFactory>("multi_vibration_1p", makeVibration1pItem),
    NamedEntry<OptionMultiFactory>("multi_vibration_2p", makeVibration2pItem),
    NamedEntry<OptionMultiFactory>("multi_wide_mode", makeWideModeItem),
};

int g_optionLinkCount = 21;

} // namespace gt2k_menu
