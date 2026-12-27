#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/button_cell_type.h"
#include "core/menu/calibration_item.h"
#include "core/menu/handicap_item.h"
#include "core/menu/key_config_item.h"
#include "core/menu/object.h"
#include "core/menu/records_menu_arg.h"
#include "core/menu/widget_record.h"
#include "core/options/option_conditions.h"
#include "core/system/pdistd_print_format.h"

extern "C" void *findPageItemResourceTexture__FUiUi(unsigned int resources, unsigned int rect);
extern "C" void *create__Q29gt2k_menu11PlayListBoxiiiiiiii(int, int, int, int, int, int, int, int);

gt2k_menu::Item *createScriptedItem(int, const void *arg, int, const void *data);

extern const char *SettingTranslations[];

namespace gt2k_menu {

int setting0Is1(const OptionControl* control) {
    return control->values.setting[0] == 1;
}

int setting0IsNot1(const OptionControl* control) {
    return control->values.setting[0] != 1;
}

int setting1Is1(const OptionControl* control) {
    return control->values.setting[1] == 1;
}

int setting1IsNot1(const OptionControl* control) {
    return control->values.setting[1] != 1;
}

int setting2Is1(const OptionControl* control) {
    return control->values.setting[2] == 1;
}

int setting2IsNot1(const OptionControl* control) {
    return control->values.setting[2] != 1;
}

int setting3Is1(const OptionControl* control) {
    return control->values.setting[3] == 1;
}

int setting3IsNot1(const OptionControl* control) {
    return control->values.setting[3] != 1;
}

int setting4Is1(const OptionControl* control) {
    return control->values.setting[4] == 1;
}

int setting4IsNot1(const OptionControl* control) {
    return control->values.setting[4] != 1;
}

int setting21Is1(const OptionControl* control) {
    return control->values.setting[21] == 1;
}

int setting21IsNot1(const OptionControl* control) {
    return control->values.setting[21] != 1;
}

int setting22Is1(const OptionControl* control) {
    return control->values.setting[22] == 1;
}

int setting22IsNot1(const OptionControl* control) {
    return control->values.setting[22] != 1;
}

int setting5Is1(const OptionControl* control) {
    return control->values.setting[5] == 1;
}

int setting5IsNot1(const OptionControl* control) {
    return control->values.setting[5] != 1;
}

int setting6Is1(const OptionControl* control) {
    return control->values.setting[6] == 1;
}

int setting6IsNot1(const OptionControl* control) {
    return control->values.setting[6] != 1;
}

int setting8Is1(const OptionControl* control) {
    return control->values.setting[8] == 1;
}

int setting8IsNot1(const OptionControl* control) {
    return control->values.setting[8] != 1;
}

int setting10Is1(const OptionControl* control) {
    return control->values.setting[10] == 1;
}

int setting10IsNot1(const OptionControl* control) {
    return control->values.setting[10] != 1;
}

int setting23Is1(const OptionControl* control) {
    return control->values.setting[23] == 1;
}

int setting23IsNot1(const OptionControl* control) {
    return control->values.setting[23] != 1;
}

int setting24Is1(const OptionControl* control) {
    return control->values.setting[24] == 1;
}

int setting24IsNot1(const OptionControl* control) {
    return control->values.setting[24] != 1;
}

int setting12Is1(const OptionControl* control) {
    return control->values.setting[12] == 1;
}

int setting12IsNot1(const OptionControl* control) {
    return control->values.setting[12] != 1;
}

int setting14Is0(const OptionControl* control) {
    return control->values.setting[14] == 0;
}

int setting14IsNot0(const OptionControl* control) {
    return control->values.setting[14] != 0;
}

int setting14Is1(const OptionControl* control) {
    return control->values.setting[14] == 1;
}

int setting14IsNot1(const OptionControl* control) {
    return control->values.setting[14] != 1;
}

int setting14Is2(const OptionControl* control) {
    return control->values.setting[14] == 2;
}

int setting14IsNot2(const OptionControl* control) {
    return control->values.setting[14] != 2;
}

int setting15Is0(const OptionControl* control) {
    return control->values.setting[15] == 0;
}

int setting15IsNot0(const OptionControl* control) {
    return control->values.setting[15] != 0;
}

int setting15Is1(const OptionControl* control) {
    return control->values.setting[15] == 1;
}

int setting15IsNot1(const OptionControl* control) {
    return control->values.setting[15] != 1;
}

int setting15Is2(const OptionControl* control) {
    return control->values.setting[15] == 2;
}

int setting15IsNot2(const OptionControl* control) {
    return control->values.setting[15] != 2;
}

int setting15Is3(const OptionControl* control) {
    return control->values.setting[15] == 3;
}

int setting15IsNot3(const OptionControl* control) {
    return control->values.setting[15] != 3;
}

int setting15Is4(const OptionControl* control) {
    return control->values.setting[15] == 4;
}

int setting15IsNot4(const OptionControl* control) {
    return control->values.setting[15] != 4;
}

int setting16Is1(const OptionControl* control) {
    return control->values.setting[16] == 1;
}

int setting16IsNot1(const OptionControl* control) {
    return control->values.setting[16] != 1;
}

int setting17Is0(const OptionControl* control) {
    return control->values.setting[17] == 0;
}

int setting17IsNot0(const OptionControl* control) {
    return control->values.setting[17] != 0;
}

int setting17Is1(const OptionControl* control) {
    return control->values.setting[17] == 1;
}

int setting17IsNot1(const OptionControl* control) {
    return control->values.setting[17] != 1;
}

int setting17Is2(const OptionControl* control) {
    return control->values.setting[17] == 2;
}

int setting17IsNot2(const OptionControl* control) {
    return control->values.setting[17] != 2;
}

int setting17Is3(const OptionControl* control) {
    return control->values.setting[17] == 3;
}

int setting17IsNot3(const OptionControl* control) {
    return control->values.setting[17] != 3;
}

int setting17Is4(const OptionControl* control) {
    return control->values.setting[17] == 4;
}

int setting17IsNot4(const OptionControl* control) {
    return control->values.setting[17] != 4;
}

int setting18Is1(const OptionControl* control) {
    return control->values.setting[18] == 1;
}

int setting18IsNot1(const OptionControl* control) {
    return control->values.setting[18] != 1;
}

int setting9Is1(const OptionControl* control) {
    return control->values.setting[9] == 1;
}

int setting9IsNot1(const OptionControl* control) {
    return control->values.setting[9] != 1;
}

void getLapsASliderRange(const OptionControl *control, int *minimum, int *maximum, int *current) {
    *minimum = 1;
    *maximum = 100;
    *current = control->values.setting[7];
}

void getLapsBSliderRange(const OptionControl *control, int *minimum, int *maximum, int *current) {
    *minimum = 1;
    *maximum = 100;
    *current = control->values.setting[11];
}

void getBalanceSliderRange(const OptionControl *control, int *minimum, int *maximum, int *current) {
    *minimum = -150;
    *maximum = 151;
    *current = control->values.setting[13];
}

#if GT3_SCREEN_POSITION_ADJUST
void getHorizontalOffsetRange(const OptionControl *control, int *minimum, int *maximum, int *current) {
    *minimum = -16;
    *maximum = 17;
    *current = control->values.setting[25];
}

void getVerticalOffsetRange(const OptionControl *control, int *minimum, int *maximum, int *current) {
    *minimum = -16;
    *maximum = 17;
    *current = control->values.setting[26];
}
#endif

static inline void formatInt(char *out, const char *format, int value) {
    pdistd::sprintf(out, format, value);
}

#if GT3_MULTI_LANGUAGE_BOOT
#define LAP_COUNT_FORMAT SettingTranslations[5]
#else
#define LAP_COUNT_FORMAT "%d laps"
#endif

void formatLapsA(const OptionControl *control, char *out) {
    formatInt(out, LAP_COUNT_FORMAT, control->values.setting[7]);
}

void formatLapsB(const OptionControl *control, char *out) {
    formatInt(out, LAP_COUNT_FORMAT, control->values.setting[11]);
}

void formatDistanceM(const OptionControl *control, char *out) {
    formatInt(out, "%d m", control->values.setting[13]);
}

#if GT3_SCREEN_POSITION_ADJUST
void formatHorizontalOffset(const OptionControl *control, char *out) {
    formatInt(out, "%2d", control->values.setting[25]);
}

void formatVerticalOffset(const OptionControl *control, char *out) {
    formatInt(out, "%2d", control->values.setting[26]);
}
#endif

KeyConfigItem *createKeyConfigA(OptionControl *control, unsigned int resources, unsigned int, unsigned int rect) {
    void *image = findPageItemResourceTexture__FUiUi(resources, rect);
    void *pages = control->secondPanel;
    return new KeyConfigItem(control, rect, image, control, pages, resources, 1, 0, 1);
}

KeyConfigItem *createKeyConfigB(OptionControl *control, unsigned int resources, unsigned int, unsigned int rect) {
    void *image = findPageItemResourceTexture__FUiUi(resources, rect);
    void *input = control->getPad1();
    void *pages = control->secondPanel;
    return new KeyConfigItem(control, rect, image, input, pages, resources, 1, 1, 1);
}

KeyConfigItem *createKeyConfigC(OptionControl *control, unsigned int resources, unsigned int, unsigned int rect) {
    void *image = findPageItemResourceTexture__FUiUi(resources, rect);
    void *pages = control->secondPanel;
    return new KeyConfigItem(control, rect, image, control, pages, resources, 1, 0, 0);
}

KeyConfigItem *createKeyConfigD(OptionControl *control, unsigned int resources, unsigned int, unsigned int rect) {
    void *image = findPageItemResourceTexture__FUiUi(resources, rect);
    void *input = control->getPad1();
    void *pages = control->secondPanel;
    return new KeyConfigItem(control, rect, image, input, pages, resources, 1, 1, 0);
}

static inline KeyConfigItem *createSteeringKeyConfig(OptionControl *control, unsigned int rect,
                                                     void *image, void *pages,
                                                     unsigned int resources, int type, int port) {
#if GT3_STACK_OPTION_HEAP
    return new KeyConfigItem(control, rect, image, control, pages, resources, type, port, 1, 1);
#else
    return new KeyConfigItem(control, rect, image, control, pages, resources, type, port, 1);
#endif
}

// The Japanese release builds the steering key items without the last flag.
KeyConfigItem *createKeyConfigE(OptionControl *control, unsigned int resources, unsigned int, unsigned int rect) {
    void *image = findPageItemResourceTexture__FUiUi(resources, rect);
    void *pages = control->secondPanel;
    int port = control->page;
    int type = control->selection;
    return createSteeringKeyConfig(control, rect, image, pages, resources, type, port);
}

KeyConfigItem *createKeyConfigF(OptionControl *control, unsigned int resources, unsigned int, unsigned int rect) {
    void *image = findPageItemResourceTexture__FUiUi(resources, rect);
    void *pages = control->secondPanel;
    int port = control->page;
    int type = control->selection;
    return createSteeringKeyConfig(control, rect, image, pages, resources, type, port);
}

// The saved options have the layout the page edits.
struct SavedOptions {
    unsigned char pad00000[0x2ff38];
    OptionValues values;
};

static inline SavedOptions *savedOptions() {
    return reinterpret_cast<SavedOptions *>(gt2k_game::getGameStatus());
}

Item *createSteeringTypeItem(void *, void *resources, void *, void *def, int player) {
    char buf[64];
    int mode;
    if (player == 0) {
        OptionValues *values = &savedOptions()->values;
        mode = values->setting[15];
    } else {
        OptionValues *values = &savedOptions()->values;
        mode = values->setting[17];
    }
    pdistd::sprintf(buf, "steering_type%d", mode + 1);
    return new Item(buf, resources, def);
}

HandicapItem *createHandicapItem(OptionControl *control, void *resources, void *, void *def, void *player) {
    void *values = &control->values;
    return new HandicapItem(values, player, def, resources);
}

CalibrationItem *createCalibrationItem(OptionControl *control, void *resources, void *, void *def, void *axis) {
    void *values = &control->values;
    int port = control->page;
    int type = control->selection;
    return new CalibrationItem(def, resources, control, values, port, type, axis);
}

class BoolItem;
class CallbackText;
struct ItemDef;

BoolItem *createBoolItem(void *context, unsigned int res, int unused, unsigned int arg,
                         int (*predicate)(void *), int isStatic);
CallbackText *createCallbackText(void *owner, unsigned int a, int unused, unsigned int b,
                                 void (*callback)(void *, char *, int), int flag);
Item *createSliderItem(int param, const PageResources *res, int unused, const ItemDef *def, int fn);

WidgetRecord g_optionRecords[] = {
    WidgetRecord("assist_asm_off", createBoolItem, setting23IsNot1),
    WidgetRecord("assist_asm_on", createBoolItem, setting23Is1),
    WidgetRecord("assist_tcs_off", createBoolItem, setting24IsNot1),
    WidgetRecord("assist_tcs_on", createBoolItem, setting24Is1),
    WidgetRecord("assist_type1_off_1p", createBoolItem, setting15IsNot0),
    WidgetRecord("assist_type1_off_2p", createBoolItem, setting17IsNot0),
    WidgetRecord("assist_type1_on_1p", createBoolItem, setting15Is0),
    WidgetRecord("assist_type1_on_2p", createBoolItem, setting17Is0),
    WidgetRecord("assist_type2_off_1p", createBoolItem, setting15IsNot1),
    WidgetRecord("assist_type2_off_2p", createBoolItem, setting17IsNot1),
    WidgetRecord("assist_type2_on_1p", createBoolItem, setting15Is1),
    WidgetRecord("assist_type2_on_2p", createBoolItem, setting17Is1),
    WidgetRecord("assist_type3_off_1p", createBoolItem, setting15IsNot2),
    WidgetRecord("assist_type3_off_2p", createBoolItem, setting17IsNot2),
    WidgetRecord("assist_type3_on_1p", createBoolItem, setting15Is2),
    WidgetRecord("assist_type3_on_2p", createBoolItem, setting17Is2),
    WidgetRecord("assist_type4_off_1p", createBoolItem, setting15IsNot3),
    WidgetRecord("assist_type4_off_2p", createBoolItem, setting17IsNot3),
    WidgetRecord("assist_type4_on_1p", createBoolItem, setting15Is3),
    WidgetRecord("assist_type4_on_2p", createBoolItem, setting17Is3),
    WidgetRecord("assist_type5_off_1p", createBoolItem, setting15IsNot4),
    WidgetRecord("assist_type5_off_2p", createBoolItem, setting17IsNot4),
    WidgetRecord("assist_type5_on_1p", createBoolItem, setting15Is4),
    WidgetRecord("assist_type5_on_2p", createBoolItem, setting17Is4),
    WidgetRecord("blink", createScriptedItem),
    WidgetRecord("calib_accel_bar", createCalibrationItem, 2),
    WidgetRecord("calib_brake_bar", createCalibrationItem, 3),
    WidgetRecord("calib_center_bar", createCalibrationItem, 1),
    WidgetRecord("calib_steer_bar", createCalibrationItem),
    WidgetRecord("force_feedback_off_1p", createBoolItem, setting16IsNot1),
    WidgetRecord("force_feedback_off_2p", createBoolItem, setting18IsNot1),
    WidgetRecord("force_feedback_on_1p", createBoolItem, setting16Is1),
    WidgetRecord("force_feedback_on_2p", createBoolItem, setting18Is1),
    WidgetRecord("gear_auto_off", createBoolItem, setting9IsNot1),
    WidgetRecord("gear_auto_on", createBoolItem, setting9Is1),
    WidgetRecord("ghost_off", createBoolItem, setting10IsNot1),
    WidgetRecord("ghost_on", createBoolItem, setting10Is1),
    WidgetRecord("handicap_1p", createHandicapItem, 1),
    WidgetRecord("handicap_2p", createHandicapItem, 2),
    WidgetRecord("key_config_1", createKeyConfigA),
    WidgetRecord("key_config_1_display", createKeyConfigC),
    WidgetRecord("key_config_2", createKeyConfigB),
    WidgetRecord("key_config_2_display", createKeyConfigD),
    WidgetRecord("key_config_steer_1", createKeyConfigE),
    WidgetRecord("key_config_steer_2", createKeyConfigF),
    WidgetRecord("menu_bgm_off_off", createBoolItem, setting1Is1),
    WidgetRecord("menu_bgm_off_on", createBoolItem, setting1IsNot1),
    WidgetRecord("menu_bgm_on_off", createBoolItem, setting1IsNot1),
    WidgetRecord("menu_bgm_on_on", createBoolItem, setting1Is1),
    WidgetRecord("menu_se_off_off", createBoolItem, setting2Is1),
    WidgetRecord("menu_se_off_on", createBoolItem, setting2IsNot1),
    WidgetRecord("menu_se_on_off", createBoolItem, setting2IsNot1),
    WidgetRecord("menu_se_on_on", createBoolItem, setting2Is1),
    WidgetRecord("race_bgm_off_off", createBoolItem, setting3Is1),
    WidgetRecord("race_bgm_off_on", createBoolItem, setting3IsNot1),
    WidgetRecord("race_bgm_on_off", createBoolItem, setting3IsNot1),
    WidgetRecord("race_bgm_on_on", createBoolItem, setting3Is1),
    WidgetRecord("race_laps", createCallbackText, formatLapsA),
    WidgetRecord("race_se_off_off", createBoolItem, setting4Is1),
    WidgetRecord("race_se_off_on", createBoolItem, setting4IsNot1),
    WidgetRecord("race_se_on_off", createBoolItem, setting4IsNot1),
    WidgetRecord("race_se_on_on", createBoolItem, setting4Is1),
    WidgetRecord("replay_bgm_off_off", createBoolItem, setting21Is1),
    WidgetRecord("replay_bgm_off_on", createBoolItem, setting21IsNot1),
    WidgetRecord("replay_bgm_on_off", createBoolItem, setting21IsNot1),
    WidgetRecord("replay_bgm_on_on", createBoolItem, setting21Is1),
    WidgetRecord("replay_se_off_off", createBoolItem, setting22Is1),
    WidgetRecord("replay_se_off_on", createBoolItem, setting22IsNot1),
    WidgetRecord("replay_se_on_off", createBoolItem, setting22IsNot1),
    WidgetRecord("replay_se_on_on", createBoolItem, setting22Is1),
    // The European release adds controls for the picture's position on the television.
#if GT3_SCREEN_POSITION_ADJUST
    WidgetRecord("screen_adjust_h", createCallbackText, formatHorizontalOffset),
    WidgetRecord("screen_adjust_v", createCallbackText, formatVerticalOffset),
#endif
    WidgetRecord("slider_race_laps", createSliderItem, getLapsASliderRange),
#if GT3_SCREEN_POSITION_ADJUST
    WidgetRecord("slider_screen_adjust_h", createSliderItem, getHorizontalOffsetRange),
    WidgetRecord("slider_screen_adjust_v", createSliderItem, getVerticalOffsetRange),
#endif
    WidgetRecord("slider_split_handicap", createSliderItem, getBalanceSliderRange),
    WidgetRecord("slider_split_race_laps", createSliderItem, getLapsBSliderRange),
    WidgetRecord("song_edit", create__Q29gt2k_menu11PlayListBoxiiiiiiii),
    WidgetRecord("song_list", create__Q29gt2k_menu11PlayListBoxiiiiiiii, 1),
    WidgetRecord("split_boost_high_off", createBoolItem, setting14IsNot2),
    WidgetRecord("split_boost_high_on", createBoolItem, setting14Is2),
    WidgetRecord("split_boost_low_off", createBoolItem, setting14IsNot1),
    WidgetRecord("split_boost_low_on", createBoolItem, setting14Is1),
    WidgetRecord("split_boost_none_off", createBoolItem, setting14IsNot0),
    WidgetRecord("split_boost_none_on", createBoolItem, setting14Is0),
    WidgetRecord("split_handicap", createCallbackText, formatDistanceM),
    WidgetRecord("split_race_laps", createCallbackText, formatLapsB),
    WidgetRecord("split_tire_damage_off_off", createBoolItem, setting12Is1),
    WidgetRecord("split_tire_damage_off_on", createBoolItem, setting12IsNot1),
    WidgetRecord("split_tire_damage_on_off", createBoolItem, setting12IsNot1),
    WidgetRecord("split_tire_damage_on_on", createBoolItem, setting12Is1),
    WidgetRecord("steering_assist_type_1p", createSteeringTypeItem),
    WidgetRecord("steering_assist_type_2p", createSteeringTypeItem, 1),
    WidgetRecord("tire_damage_off_off", createBoolItem, setting8Is1),
    WidgetRecord("tire_damage_off_on", createBoolItem, setting8IsNot1),
    WidgetRecord("tire_damage_on_off", createBoolItem, setting8IsNot1),
    WidgetRecord("tire_damage_on_on", createBoolItem, setting8Is1),
    WidgetRecord("vib1_off_off", createBoolItem, setting5Is1),
    WidgetRecord("vib1_off_on", createBoolItem, setting5IsNot1),
    WidgetRecord("vib1_on_off", createBoolItem, setting5IsNot1),
    WidgetRecord("vib1_on_on", createBoolItem, setting5Is1),
    WidgetRecord("vib2_off_off", createBoolItem, setting6Is1),
    WidgetRecord("vib2_off_on", createBoolItem, setting6IsNot1),
    WidgetRecord("vib2_on_off", createBoolItem, setting6IsNot1),
    WidgetRecord("vib2_on_on", createBoolItem, setting6Is1),
    WidgetRecord("wide_mode_off_off", createBoolItem, setting0Is1),
    WidgetRecord("wide_mode_off_on", createBoolItem, setting0IsNot1),
    WidgetRecord("wide_mode_on_off", createBoolItem, setting0IsNot1),
    WidgetRecord("wide_mode_on_on", createBoolItem, setting0Is1),
};

int g_optionRecordCount = sizeof(g_optionRecords) / sizeof(g_optionRecords[0]);

} // namespace gt2k_menu
