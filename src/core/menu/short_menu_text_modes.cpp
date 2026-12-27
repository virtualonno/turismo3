#include "core/garage/machine_test_record.h"
#include "core/garage/race_category.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/garage/reguration_result.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_display_types.h"
#include "core/hud/race_hud_types.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"
#include "core/menu/shortmenu_control_type.h"
#include "core/menu/object.h"
#include "core/menu/short_menu_text.h"
#include "core/menu/page_manager.h"
#include "core/menu/widget_record.h"
#include "core/race/race_units.h"
#include "core/system/pdistd_heap.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/virtual_slot.h"
#include <new>

struct DatabaseIoContext;

extern "C" {
void *findPageItemResourceTexture__FUiUi(unsigned int a, unsigned int b);
void syncMenuImageDimensions(void *image);
const char *raceCategoryPrefix__Fi(int category);
void formatResultTime__FPci(char *buf, int timeMs);
const char *getMcTrackPrefix__FUl(unsigned long key);
void *getGameStatus__9gt2k_gamev();
void *readDatabaseFile(const char *path, void *memory, int size, int flags, DatabaseIoContext *context);
void relocateTexture__FPv(void *tex);

extern DatabaseIoContext databaseIoContext;
extern const char *ShortMenuTranslations[];
extern RaceUnits raceUnits;
}

struct ShortMenuGameStatus {
    unsigned char pad00[0x2e560];
    MachineTestRecordSet machineTest;
};

struct ShortMenuEntry16 {
    int time;
    const char *name;
    int highlight;
    float speed;
};

struct ShortMenuEntry24 {
    unsigned long key;
    int count;
    int time;
    int highlight;
    int pad14;
};

struct LicensePageView;

struct ShortMenuTextState {
    int mode;
    int pad04[3];
    int flag;
    int pad14[4];
    int totalTime;
    int pad28;
    int totalLapCount;
    int lapIndex;
    LicensePageView *page;
    ShortMenuEntry24 entries24[6];
    ShortMenuEntry16 entries16[4];
};

struct LicenseRaceTime {
    unsigned char minutes;
    unsigned char seconds;
    unsigned short millis;

    int toMs() const { return minutes * 60000 + seconds * 1000 + millis; }
};

struct LicenseRecordData {
    unsigned char pad00[0x1c4];
    LicenseRaceTime gold;
    LicenseRaceTime silver;
    LicenseRaceTime bronze;
};

struct LicenseArgBox {
    unsigned char pad00[0x18];
    LicenseRecordData *record;
};

struct LicensePageView {
    unsigned char pad00[0x54];
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual LicenseArgBox *getArg();
};

extern ShortMenuTextState *g_shortMenuTextState;

namespace gt2k_menu {

void setShortMenuTextMode2() { g_shortMenuTextState->mode = 2; }
int g_shortmenuEventCount = 21;
void setShortMenuTextMode1() { g_shortMenuTextState->mode = 1; }
void setShortMenuTextMode3() { g_shortMenuTextState->mode = 3; }
void setShortMenuTextMode4() { g_shortMenuTextState->mode = 4; }
void setShortMenuTextMode6() { g_shortMenuTextState->mode = 6; }
void setShortMenuTextMode5() { g_shortMenuTextState->mode = 5; }
void setShortMenuTextMode8() { g_shortMenuTextState->mode = 8; }
void setShortMenuTextMode9() { g_shortMenuTextState->mode = 9; }
void setShortMenuTextMode11() { g_shortMenuTextState->mode = 11; }
void setShortMenuTextMode10() { g_shortMenuTextState->mode = 10; }
void setShortMenuTextMode14() { g_shortMenuTextState->mode = 14; }
void setShortMenuTextMode12() { g_shortMenuTextState->mode = 12; }
void setShortMenuTextMode13() { g_shortMenuTextState->mode = 13; }
void setShortMenuTextMode16() { g_shortMenuTextState->mode = 16; }
void setShortMenuTextMode7() { g_shortMenuTextState->mode = 7; }
void setShortMenuTextMode17() { g_shortMenuTextState->mode = 17; }
void enableShortMenuTextFlag() { g_shortMenuTextState->flag = 1; }
void disableShortMenuTextFlag() { g_shortMenuTextState->flag = 0; }
void setShortMenuTextMode15() { g_shortMenuTextState->mode = 15; }
void emptyShortMenuTextMode() {}

ShortMenuText *createShortMenuTotalTimeItem(void *, unsigned int a, void *, unsigned int b) {
    void *res = findPageItemResourceTexture__FUiUi(a, b);
    ShortMenuText *item = new ShortMenuText(b, res);
    formatResultTime__FPci(item->text, g_shortMenuTextState->totalTime);
    item->setText(item->text);
    return item;
}

ShortMenuText *createShortMenuSpeedItem(void *, unsigned int a, void *, unsigned int b, int index) {
    void *res = findPageItemResourceTexture__FUiUi(a, b);
    ShortMenuText *item = new ShortMenuText(b, res);
    ShortMenuEntry16 *entry = &g_shortMenuTextState->entries16[index];
    float spd = raceUnits.speed(entry->speed);
    pdistd::sprintf(item->text, "%4.1f %s", spd, raceUnits.speedLabel());
    item->setText(item->text);
    return item;
}

ShortMenuText *createShortMenuLapTimeItem(void *, unsigned int a, void *, unsigned int b, int index) {
    void *res = findPageItemResourceTexture__FUiUi(a, b);
    ShortMenuText *item = new ShortMenuText(b, res);
    ShortMenuEntry16 *entry = &g_shortMenuTextState->entries16[index];
    formatResultTime__FPci(item->text, entry->time);
    item->setText(item->text);
    if (entry->highlight != 0) {
        item->color() = 0x800080ff;
    }
    return item;
}

ShortMenuText *createShortMenuDriverNameItem(void *, unsigned int a, void *, unsigned int b, int index) {
    void *res = findPageItemResourceTexture__FUiUi(a, b);
    ShortMenuText *item = new ShortMenuText(b, res);
    ShortMenuEntry16 *entry = &g_shortMenuTextState->entries16[index];
    const char *name = entry->name;
    if (name == 0) {
        item->setText("Polyphony Digital");
    } else {
        item->setText(name);
    }
    if (entry->highlight != 0) {
        item->color() = 0x800080ff;
    }
    return item;
}

ShortMenuText *createShortMenuCourseItem(void *, unsigned int a, void *, unsigned int b, int index) {
    void *res = findPageItemResourceTexture__FUiUi(a, b);
    ShortMenuText *item = new ShortMenuText(b, res);
    ShortMenuEntry24 *entry = &g_shortMenuTextState->entries24[index];
    unsigned long key = entry->key;
    if (key == 0) {
        item->setText("---");
    } else {
        char buf[128];
        pdistd::sprintf(buf, "%s", getMcTrackPrefix__FUl(key));
        item->setText(buf);
        if (entry->highlight != 0) {
            item->color() = 0x800080ff;
        }
    }
    return item;
}

ShortMenuText *createShortMenuMachineTestTimeItem(void *, unsigned int a, void *, unsigned int b,
                                                  int mode, int index) {
    void *res = findPageItemResourceTexture__FUiUi(a, b);
    ShortMenuText *item = new ShortMenuText(b, res);
    MachineTestRecordSet *mt = &static_cast<ShortMenuGameStatus *>(getGameStatus__9gt2k_gamev())->machineTest;
    formatResultTime__FPci(item->text, mt->getTime(mode, index));
    item->setText(item->text);
    return item;
}

ShortMenuText *createShortMenuLapSectorTimeItem(void *, unsigned int a, void *, unsigned int b,
                                                int index) {
    void *res = findPageItemResourceTexture__FUiUi(a, b);
    ShortMenuText *item = new ShortMenuText(b, res);
    ShortMenuEntry24 *entry = &g_shortMenuTextState->entries24[index];
    formatResultTime__FPci(item->text, entry->time);
    item->setText(item->text);
    if (entry->highlight != 0) {
        item->color() = 0x800080ff;
    }
    return item;
}

ShortMenuText *createShortMenuLapCountItem(void *, unsigned int a, void *, unsigned int b, int index) {
    void *res = findPageItemResourceTexture__FUiUi(a, b);
    ShortMenuText *item = new ShortMenuText(b, res);
    ShortMenuEntry24 *entry = &g_shortMenuTextState->entries24[index];
    int count = entry->count;
    if (count >= 2) {
        pdistd::sprintf(item->text, "%d %s", count, ShortMenuTranslations[5]);
    } else {
        pdistd::sprintf(item->text, "%d %s", count, ShortMenuTranslations[4]);
    }
    item->setText(item->text);
    if (entry->highlight != 0) {
        item->color() = 0x800080ff;
    }
    return item;
}

ShortMenuText *createShortMenuTotalLapCountItem(void *, unsigned int a, void *, unsigned int b) {
    void *res = findPageItemResourceTexture__FUiUi(a, b);
    ShortMenuText *item = new ShortMenuText(b, res);
    int count = g_shortMenuTextState->totalLapCount;
    if (count >= 2) {
        pdistd::sprintf(item->text, "%d %s", count, ShortMenuTranslations[3]);
    } else {
        pdistd::sprintf(item->text, "%d %s", count, ShortMenuTranslations[2]);
    }
    item->setText(item->text);
    return item;
}

ShortMenuText *createShortMenuLicenseTargetItem(void *, unsigned int a, void *, unsigned int b,
                                                int mode) {
    char buf[128];
    void *res = findPageItemResourceTexture__FUiUi(a, b);
    ShortMenuText *item = new ShortMenuText(b, res);
    LicensePageView *page = g_shortMenuTextState->page;
    LicenseArgBox *arg = page->getArg();
    switch (mode) {
    case 0: {
        RaceCategory category;
        int number;
        parseRaceCode(reinterpret_cast<const char *>(getGameStatus__9gt2k_gamev()) + 0x3080c, &category, &number);
        const char *prefix = raceCategoryPrefix__Fi(category);
        pdistd::sprintf(buf, "%s%d", prefix, number + 1);
        break;
    }
    case 1:
        formatResultTime__FPci(buf, arg->record->gold.minutes * 60000 + arg->record->gold.seconds * 1000 +
                                        arg->record->gold.millis);
        break;
    case 2:
        formatResultTime__FPci(buf, arg->record->silver.minutes * 60000 + arg->record->silver.seconds * 1000 +
                                        arg->record->silver.millis);
        break;
    case 3:
        formatResultTime__FPci(buf, arg->record->bronze.minutes * 60000 + arg->record->bronze.seconds * 1000 +
                                        arg->record->bronze.millis);
        break;
    }
    item->setText(buf);
    return item;
}

ShortMenuText *createShortMenuLapHeaderItem(void *, unsigned int a, void *, unsigned int b) {
    void *res = findPageItemResourceTexture__FUiUi(a, b);
    ShortMenuText *item = new ShortMenuText(b, res);
    int lap = g_shortMenuTextState->lapIndex + 1;
    pdistd::sprintf(item->text, "%s%d%s", ShortMenuTranslations[0], lap, ShortMenuTranslations[1]);
    item->setText(item->text);
    return item;
}

Item *createShortMenuKjmImageItem(void *, unsigned int, void *, unsigned int b) {
    void *buf = pdistd::memalign(64, 16384);
    if (!readDatabaseFile("database/kjmtest.img", buf, 16384, 1, &databaseIoContext)) {
        return 0;
    }
    relocateTexture__FPv(buf);
    Item *item = new Item(static_cast<int>(b), 0);
    *reinterpret_cast<void **>(reinterpret_cast<unsigned char *>(item) + 0xcc) = buf;
    syncMenuImageDimensions(item);
    return item;
}

void emptyShortMenuItem() {}

extern PageEvent g_shortmenuEvents[];

PageEvent g_shortmenuEvents[21] = {
    PageEvent("qm_demo", setShortMenuTextMode15),
    PageEvent("qm_dummy", emptyShortMenuTextMode),
    PageEvent("qm_exit", setShortMenuTextMode1),
    PageEvent("qm_free_run", setShortMenuTextMode5),
    PageEvent("qm_go_race", setShortMenuTextMode6),
    PageEvent("qm_load_ghost", setShortMenuTextMode10),
    PageEvent("qm_load_setting", setShortMenuTextMode12),
    PageEvent("qm_logger", setShortMenuTextMode14),
    PageEvent("qm_next_session", setShortMenuTextMode7),
    PageEvent("qm_no", disableShortMenuTextFlag),
    PageEvent("qm_option", setShortMenuTextMode8),
    PageEvent("qm_records", setShortMenuTextMode17),
    PageEvent("qm_replay", setShortMenuTextMode2),
    PageEvent("qm_save_game", setShortMenuTextMode16),
    PageEvent("qm_save_ghost", setShortMenuTextMode11),
    PageEvent("qm_save_replay", setShortMenuTextMode9),
    PageEvent("qm_save_setting", setShortMenuTextMode13),
    PageEvent("qm_setting", setShortMenuTextMode4),
    PageEvent("qm_start", setShortMenuTextMode6),
    PageEvent("qm_try_again", setShortMenuTextMode3),
    PageEvent("qm_yes", enableShortMenuTextFlag),
};

extern WidgetRecord g_shortmenuRecords[];

WidgetRecord g_shortmenuRecords[45] = {
    WidgetRecord("qm_best_time", createShortMenuTotalTimeItem),
    WidgetRecord("qm_laps", createShortMenuTotalLapCountItem),
    WidgetRecord("qm_license_name", createShortMenuLicenseTargetItem),
    WidgetRecord("qm_license_time_bronz", createShortMenuLicenseTargetItem, 3),
    WidgetRecord("qm_license_time_gold", createShortMenuLicenseTargetItem, 1),
    WidgetRecord("qm_license_time_silver", createShortMenuLicenseTargetItem, 2),
    WidgetRecord("qm_list_car_name1", createShortMenuCourseItem),
    WidgetRecord("qm_list_car_name2", createShortMenuCourseItem, 1),
    WidgetRecord("qm_list_car_name3", createShortMenuCourseItem, 2),
    WidgetRecord("qm_list_car_name4", createShortMenuCourseItem, 3),
    WidgetRecord("qm_list_car_name5", createShortMenuCourseItem, 4),
    WidgetRecord("qm_list_car_name6", createShortMenuCourseItem, 5),
    WidgetRecord("qm_list_time1", createShortMenuLapSectorTimeItem),
    WidgetRecord("qm_list_time2", createShortMenuLapSectorTimeItem, 1),
    WidgetRecord("qm_list_time3", createShortMenuLapSectorTimeItem, 2),
    WidgetRecord("qm_list_time4", createShortMenuLapSectorTimeItem, 3),
    WidgetRecord("qm_list_time5", createShortMenuLapSectorTimeItem, 4),
    WidgetRecord("qm_list_time6", createShortMenuLapSectorTimeItem, 5),
    WidgetRecord("qm_mt_1000_time_rank01", createShortMenuMachineTestTimeItem),
    WidgetRecord("qm_mt_1000_time_rank02", createShortMenuMachineTestTimeItem, 0, 1),
    WidgetRecord("qm_mt_1000_time_rank03", createShortMenuMachineTestTimeItem, 0, 2),
    WidgetRecord("qm_mt_1000_time_rank04", createShortMenuMachineTestTimeItem, 0, 3),
    WidgetRecord("qm_mt_1000_time_rank05", createShortMenuMachineTestTimeItem, 0, 4),
    WidgetRecord("qm_pt1", createShortMenuLapCountItem),
    WidgetRecord("qm_pt2", createShortMenuLapCountItem, 1),
    WidgetRecord("qm_pt3", createShortMenuLapCountItem, 2),
    WidgetRecord("qm_pt4", createShortMenuLapCountItem, 3),
    WidgetRecord("qm_pt5", createShortMenuLapCountItem, 4),
    WidgetRecord("qm_pt6", createShortMenuLapCountItem, 5),
    WidgetRecord("qm_rank_name1", createShortMenuDriverNameItem),
    WidgetRecord("qm_rank_name2", createShortMenuDriverNameItem, 1),
    WidgetRecord("qm_rank_name3", createShortMenuDriverNameItem, 2),
    WidgetRecord("qm_rank_name4", createShortMenuDriverNameItem, 3),
    WidgetRecord("qm_rank_name5", createShortMenuDriverNameItem, 4),
    WidgetRecord("qm_rank_speed1", createShortMenuSpeedItem),
    WidgetRecord("qm_rank_speed2", createShortMenuSpeedItem, 1),
    WidgetRecord("qm_rank_speed3", createShortMenuSpeedItem, 2),
    WidgetRecord("qm_rank_speed4", createShortMenuSpeedItem, 3),
    WidgetRecord("qm_rank_speed5", createShortMenuSpeedItem, 4),
    WidgetRecord("qm_rank_time1", createShortMenuLapTimeItem),
    WidgetRecord("qm_rank_time2", createShortMenuLapTimeItem, 1),
    WidgetRecord("qm_rank_time3", createShortMenuLapTimeItem, 2),
    WidgetRecord("qm_rank_time4", createShortMenuLapTimeItem, 3),
    WidgetRecord("qm_rank_time5", createShortMenuLapTimeItem, 4),
    WidgetRecord("qm_session_num", createShortMenuLapHeaderItem),
};

int g_shortmenuRecordCount = 45;

} // namespace gt2k_menu
