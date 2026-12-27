#include "core/garage/status_slots.h"
#include "core/garage/tuning_garage.h"
#include "core/menu/menu_entry.h"
#include "core/menu/records_menu_arg.h"
#include "gt3/compiler.h"
#include <string.h>
#include "core/menu/operator_base.h"
#include "core/menu/smart_index_double_range.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"

struct ArcadeStateValue {
    unsigned char base[3656];
    int value;
};

ee_u64 gtmodeRootPageValue(unsigned int param_0) {
    return ((ArcadeStateValue *)param_0)->value;
}

namespace gt2k_menu {

static inline StatusSlots *eventSlots() {
    unsigned char *status = reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus());
    return reinterpret_cast<StatusSlots *>(status + 0x307c8);
}

int takeEventSlot() {
    const char *name = eventSlots()->name;
    int slot = name[strlen(name) - 1] - '1';
    eventSlots()->setName("");
    return slot < 0 || slot > 7 ? 0 : slot;
}

int takeEventDigit() {
    const char *name = eventSlots()->name;
    int digit = name[strlen(name) - 1] - '0';
    eventSlots()->setName("");
    int result = 0;
    if (digit >= 0)
        result = digit;
    return result;
}

int takeEventNumber() {
    const char *name = eventSlots()->name;
    int length = strlen(name);
    int number = (name[length - 2] - '0') * 10 + (name[length - 1] - '0');
    if (reinterpret_cast<GarageSession *>(eventSlots())->raceMode != 2)
        ++number;
    eventSlots()->setName("");
    int result = 0;
    if (number >= 0)
        result = number;
    return result;
}

MenuEntry_8 gtmodePageFactories[92] = {
    MenuEntry_8("lc/lc_a", (void *)takeEventSlot),
    MenuEntry_8("lc/lc_b", (void *)takeEventSlot),
    MenuEntry_8("lc/lc_d", (void *)takeEventSlot),
    MenuEntry_8("lc/lc_ia", (void *)takeEventSlot),
    MenuEntry_8("lc/lc_ib", (void *)takeEventSlot),
    MenuEntry_8("lc/lc_s", (void *)takeEventSlot),
    MenuEntry_8("r/amateur/g_4wd_n", (void *)takeEventDigit),
    MenuEntry_8("r/amateur/g_80sports_n", (void *)takeEventDigit),
    MenuEntry_8("r/amateur/galtezza_n", (void *)takeEventNumber),
    MenuEntry_8("r/amateur/gboxer_n", (void *)takeEventDigit),
    MenuEntry_8("r/amateur/gdeu_touring_n", (void *)takeEventNumber),
    MenuEntry_8("r/amateur/gdream_n", (void *)takeEventNumber),
    MenuEntry_8("r/amateur/geurope_n", (void *)takeEventNumber),
    MenuEntry_8("r/amateur/gevolution_n", (void *)takeEventDigit),
    MenuEntry_8("r/amateur/gff_n", (void *)takeEventDigit),
    MenuEntry_8("r/amateur/gfr_n", (void *)takeEventDigit),
    MenuEntry_8("r/amateur/ggtallstar_n", (void *)takeEventNumber),
    MenuEntry_8("r/amateur/ggtr_n", (void *)takeEventDigit),
    MenuEntry_8("r/amateur/ggtworld_n", (void *)takeEventNumber),
    MenuEntry_8("r/amateur/gjapan_n", (void *)takeEventNumber),
    MenuEntry_8("r/amateur/gjgtc_n", (void *)takeEventNumber),
    MenuEntry_8("r/amateur/gmercedes_n", (void *)takeEventDigit),
    MenuEntry_8("r/amateur/gmr_n", (void *)takeEventDigit),
    MenuEntry_8("r/amateur/gna_n", (void *)takeEventDigit),
    MenuEntry_8("r/amateur/gstar_n", (void *)takeEventDigit),
    MenuEntry_8("r/amateur/gtt_n", (void *)takeEventNumber),
    MenuEntry_8("r/amateur/gturbo_n", (void *)takeEventDigit),
    MenuEntry_8("r/amateur/gtype_r_n", (void *)takeEventNumber),
    MenuEntry_8("r/amateur/gusa_n", (void *)takeEventNumber),
    MenuEntry_8("r/beginner/g_4wd_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/g_80sports_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/galtezza_e", (void *)takeEventNumber),
    MenuEntry_8("r/beginner/gbeetle_e", (void *)takeEventNumber),
    MenuEntry_8("r/beginner/gclubman_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/gevolution_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/gff_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/gfr_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/ggtworld_e", (void *)takeEventNumber),
    MenuEntry_8("r/beginner/gkcar_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/gmercedes_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/gmr_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/gna_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/gspider_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/gstar_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/gsunday_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/gtt_e", (void *)takeEventNumber),
    MenuEntry_8("r/beginner/gturbo_e", (void *)takeEventDigit),
    MenuEntry_8("r/beginner/gtype_r_e", (void *)takeEventNumber),
    MenuEntry_8("r/beginner/gvitz_e", (void *)takeEventNumber),
    MenuEntry_8("r/dirt/dr_route5wet_a", (void *)takeEventDigit),
    MenuEntry_8("r/dirt/dr_smokymt_a", (void *)takeEventDigit),
    MenuEntry_8("r/dirt/dr_swiss_a", (void *)takeEventDigit),
    MenuEntry_8("r/dirt/dr_tahiticircuit_a", (void *)takeEventDigit),
    MenuEntry_8("r/dirt/dr_tahitimaze_a", (void *)takeEventDigit),
    MenuEntry_8("r/dirt/droute5wet_a", (void *)takeEventDigit),
    MenuEntry_8("r/dirt/dsmokymt_a", (void *)takeEventDigit),
    MenuEntry_8("r/dirt/dswiss_a", (void *)takeEventDigit),
    MenuEntry_8("r/dirt/dtahiticircuit_a", (void *)takeEventDigit),
    MenuEntry_8("r/dirt/dtahitimaze_a", (void *)takeEventDigit),
    MenuEntry_8("r/end/eakasaka_n", (void *)takeEventDigit),
    MenuEntry_8("r/end/egrandvalley300_n", (void *)takeEventDigit),
    MenuEntry_8("r/end/elaguna200_n", (void *)takeEventDigit),
    MenuEntry_8("r/end/emonaco_n", (void *)takeEventDigit),
    MenuEntry_8("r/end/eroadster_n", (void *)takeEventDigit),
    MenuEntry_8("r/end/erome2h_n", (void *)takeEventDigit),
    MenuEntry_8("r/end/eroute11_n", (void *)takeEventDigit),
    MenuEntry_8("r/end/eseattle100_n", (void *)takeEventDigit),
    MenuEntry_8("r/end/essw150_n", (void *)takeEventDigit),
    MenuEntry_8("r/end/etrialmt2h_n", (void *)takeEventDigit),
    MenuEntry_8("r/pro/g_4wd_h", (void *)takeEventDigit),
    MenuEntry_8("r/pro/gboxer_h", (void *)takeEventDigit),
    MenuEntry_8("r/pro/gbritish_h", (void *)takeEventDigit),
    MenuEntry_8("r/pro/gclio_h", (void *)takeEventNumber),
    MenuEntry_8("r/pro/gdream_h", (void *)takeEventNumber),
    MenuEntry_8("r/pro/gelise_h", (void *)takeEventNumber),
    MenuEntry_8("r/pro/gf1_h", (void *)takeEventNumber),
    MenuEntry_8("r/pro/gff_h", (void *)takeEventDigit),
    MenuEntry_8("r/pro/gfr_h", (void *)takeEventDigit),
    MenuEntry_8("r/pro/ggtallstar_h", (void *)takeEventNumber),
    MenuEntry_8("r/pro/ggtr_h", (void *)takeEventDigit),
    MenuEntry_8("r/pro/ggtworld_h", (void *)takeEventNumber),
    MenuEntry_8("r/pro/gitaly_h", (void *)takeEventDigit),
    MenuEntry_8("r/pro/gjgtc_h", (void *)takeEventNumber),
    MenuEntry_8("r/pro/gmr_h", (void *)takeEventDigit),
    MenuEntry_8("r/pro/gna_h", (void *)takeEventDigit),
    MenuEntry_8("r/pro/gpolyphony_h", (void *)takeEventNumber),
    MenuEntry_8("r/pro/gspider_h", (void *)takeEventDigit),
    MenuEntry_8("r/pro/gturbo_h", (void *)takeEventDigit),
    MenuEntry_8("r/pro/gtuscan_h", (void *)takeEventNumber),
    MenuEntry_8("r/pro/gvitz_h", (void *)takeEventNumber),
    MenuEntry_8("r/pro/gwind_h", (void *)takeEventDigit),
    MenuEntry_8("root", (void *)gtmodeRootPageValue),
};

extern const int gtmodePageFactoryCount = 92;

} // namespace gt2k_menu
