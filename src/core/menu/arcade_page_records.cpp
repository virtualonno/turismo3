#include "core/garage/course_ranks.h"
#include "core/garage/event_times.h"
#include "core/garage/grouped_records.h"
#include "core/garage/record_data.h"
#include "core/menu/arcade_control.h"
#include "core/menu/arcade_progress.h"
#include "core/menu/callback_item.h"
#include "core/menu/connect_status.h"
#include "core/menu/menu_color.h"
#include "core/menu/menu_command.h"
#include "core/menu/menu_entry.h"
#include "core/menu/mpeg_image.h"
#include "core/menu/object.h"
#include "core/menu/records_menu_arg.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/video_mode.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"

extern "C" {
int localPortIndex(int slot);
unsigned long carDatabaseKey(const char *name);
void *findPageItemResourceTexture__FUiUi(unsigned int resources, unsigned int rect);
int startTransitiveScript(void *item, const void *animation);
extern const gt2k_menu::MenuCommand g_arcadePrizeAnim[3];
static const gt2k_menu::MenuCommand g_arcadeFrameAnim[9] __asm__("g_arcadeFrameAnim") = {
    { gt2k_menu::MenuCommand::SetColor, { 0 }, 0, 0, { 0.5f, 0.5f, 0.5f, 0.5f }, 0 },
    { gt2k_menu::MenuCommand::Wait, { 0 }, 0, 0, { 2.0f }, 1 },
    { gt2k_menu::MenuCommand::FadeTwoCornerColors, { 0 }, 2, 0, { 0.0f, 0.0f, 0.0f, -1.0f, 0.5f }, 1 },
    { gt2k_menu::MenuCommand::FadeTwoCornerColors, { 1 }, 3, 0, { 0.0f, 0.0f, 0.0f, -1.0f, 0.5f }, 1 },
    { gt2k_menu::MenuCommand::Wait, { 0 }, 0, 0, { 4.0f }, 1 },
    { gt2k_menu::MenuCommand::FadeTwoCornerColors, { 0 }, 2, 0, { 0.0f, 0.0f, 0.0f, 1.0f, 0.5f }, 1 },
    { gt2k_menu::MenuCommand::FadeTwoCornerColors, { 1 }, 3, 0, { 0.0f, 0.0f, 0.0f, 1.0f, 0.5f }, 1 },
    { gt2k_menu::MenuCommand::Wait, { 0 }, 0, 0, { 2.0f }, 1 },
    { gt2k_menu::MenuCommand::Restart, { 0 }, 0, 0, { 0.0f }, 0 },
};
static const gt2k_menu::MenuCommand g_arcadeCursorAnim[9] __asm__("g_arcadeCursorAnim") = {
    { gt2k_menu::MenuCommand::SetColor, { 0 }, 0, 0, { 0.5f, 0.5f, 0.5f }, 0 },
    { gt2k_menu::MenuCommand::Wait, { 0 }, 0, 0, { 2.0f }, 1 },
    { gt2k_menu::MenuCommand::FadeTwoCornerColors, { 0 }, 2, 0, { 0.0f, 0.0f, 0.0f, 1.0f, 0.5f }, 1 },
    { gt2k_menu::MenuCommand::FadeTwoCornerColors, { 1 }, 3, 0, { 0.0f, 0.0f, 0.0f, 1.0f, 0.5f }, 1 },
    { gt2k_menu::MenuCommand::Wait, { 0 }, 0, 0, { 4.0f }, 1 },
    { gt2k_menu::MenuCommand::FadeTwoCornerColors, { 0 }, 2, 0, { 0.0f, 0.0f, 0.0f, -1.0f, 0.5f }, 1 },
    { gt2k_menu::MenuCommand::FadeTwoCornerColors, { 1 }, 3, 0, { 0.0f, 0.0f, 0.0f, -1.0f, 0.5f }, 1 },
    { gt2k_menu::MenuCommand::Wait, { 0 }, 0, 0, { 2.0f }, 1 },
    { gt2k_menu::MenuCommand::Restart, { 0 }, 0, 0, { 0.0f }, 0 },
};
}

gt2k_menu::Item *createScriptedItem(int, const void *arg, int, const void *data);

namespace gt2k_menu {

class ArcadeControl;
class FlashItem;
class PageResources;

Item *createBlinkingCursor(void *control, unsigned int resources, int index, unsigned int rect);
Item *createBlinkingFrame(void *control, unsigned int resources, int index, unsigned int rect);
Item *createButton(ArcadeControl *page, const void *arg, int index, const void *data);
Item *createConnectStatus(void *control, const void *resources, int index, const void *rect);
Item *createCountdownItem(void *control, PageResources *resources);
Item *createCourseClearMark(void *control, void *resources, int index, void *rect, int course,
                            int difficulty);
Item *createCourseDescription(void *control, void *resources, int index, void *rect, int course);
Item *createCourseMini(void *control, void *resources, int index, void *rect, int course);
Item *createCoursePrize(void *, void *resources, int, void *rect, int first, int limit, int difficulty);
FlashItem *createFlashItem(const void *unused, const void *arg, const void *unused2, const void *data);
void createFirstButton(ArcadeControl *page, const void *arg, int index, const void *data);
Item *createPortNameItem(void *control, PageResources *resources);
void createSecondButton(ArcadeControl *page, const void *arg, int index, const void *data);
Item *createUnlockedCourseBanner(void *control, const void *resources, int index, const void *rect);
Item *createUnlockedCourseItem(void *control, const void *resources, int index, const void *rect);

MenuEntry_24 arcadePageRecords[234] = {
    MenuEntry_24("blink", (void *)createScriptedItem),
    MenuEntry_24("connect_status", (void *)createConnectStatus),
    MenuEntry_24("countdown", (void *)createCountdownItem),
    MenuEntry_24("course_logo_01", (void *)createCourseMini),
    MenuEntry_24("course_logo_02", (void *)createCourseMini, 1),
    MenuEntry_24("course_logo_03", (void *)createCourseMini, 2),
    MenuEntry_24("course_logo_04", (void *)createCourseMini, 3),
    MenuEntry_24("course_logo_05", (void *)createCourseMini, 4),
    MenuEntry_24("course_logo_06", (void *)createCourseMini, 5),
    MenuEntry_24("course_logo_07", (void *)createCourseMini, 6),
    MenuEntry_24("course_logo_08", (void *)createCourseMini, 7),
    MenuEntry_24("course_logo_09", (void *)createCourseMini, 8),
    MenuEntry_24("course_logo_10", (void *)createCourseMini, 9),
    MenuEntry_24("course_logo_11", (void *)createCourseMini, 10),
    MenuEntry_24("course_logo_12", (void *)createCourseMini, 11),
    MenuEntry_24("course_logo_13", (void *)createCourseMini, 12),
    MenuEntry_24("course_logo_14", (void *)createCourseMini, 13),
    MenuEntry_24("course_logo_15", (void *)createCourseMini, 14),
    MenuEntry_24("course_logo_16", (void *)createCourseMini, 15),
    MenuEntry_24("course_logo_17", (void *)createCourseMini, 16),
    MenuEntry_24("course_logo_18", (void *)createCourseMini, 17),
    MenuEntry_24("course_logo_19", (void *)createCourseMini, 18),
    MenuEntry_24("course_logo_20", (void *)createCourseMini, 19),
    MenuEntry_24("course_logo_21", (void *)createCourseMini, 20),
    MenuEntry_24("course_logo_22", (void *)createCourseMini, 21),
    MenuEntry_24("course_logo_23", (void *)createCourseMini, 22),
    MenuEntry_24("course_logo_24", (void *)createCourseMini, 23),
    MenuEntry_24("course_logo_25", (void *)createCourseMini, 24),
    MenuEntry_24("course_logo_26", (void *)createCourseMini, 25),
    MenuEntry_24("course_logo_27", (void *)createCourseMini, 26),
    MenuEntry_24("course_logo_28", (void *)createCourseMini, 27),
    MenuEntry_24("course_logo_29", (void *)createCourseMini, 28),
    MenuEntry_24("course_logo_30", (void *)createCourseMini, 29),
    MenuEntry_24("course_logo_31", (void *)createCourseMini, 30),
    MenuEntry_24("course_logo_32", (void *)createCourseMini, 31),
    MenuEntry_24("course_logo_33", (void *)createCourseMini, 32),
    MenuEntry_24("course_logo_34", (void *)createCourseMini, 33),
    MenuEntry_24("course_name_01", (void *)createCourseDescription),
    MenuEntry_24("course_name_02", (void *)createCourseDescription, 1),
    MenuEntry_24("course_name_03", (void *)createCourseDescription, 2),
    MenuEntry_24("course_name_04", (void *)createCourseDescription, 3),
    MenuEntry_24("course_name_05", (void *)createCourseDescription, 4),
    MenuEntry_24("course_name_06", (void *)createCourseDescription, 5),
    MenuEntry_24("course_name_07", (void *)createCourseDescription, 6),
    MenuEntry_24("course_name_08", (void *)createCourseDescription, 7),
    MenuEntry_24("course_name_09", (void *)createCourseDescription, 8),
    MenuEntry_24("course_name_10", (void *)createCourseDescription, 9),
    MenuEntry_24("course_name_11", (void *)createCourseDescription, 10),
    MenuEntry_24("course_name_12", (void *)createCourseDescription, 11),
    MenuEntry_24("course_name_13", (void *)createCourseDescription, 12),
    MenuEntry_24("course_name_14", (void *)createCourseDescription, 13),
    MenuEntry_24("course_name_15", (void *)createCourseDescription, 14),
    MenuEntry_24("course_name_16", (void *)createCourseDescription, 15),
    MenuEntry_24("course_name_17", (void *)createCourseDescription, 16),
    MenuEntry_24("course_name_18", (void *)createCourseDescription, 17),
    MenuEntry_24("course_name_19", (void *)createCourseDescription, 18),
    MenuEntry_24("course_name_20", (void *)createCourseDescription, 19),
    MenuEntry_24("course_name_21", (void *)createCourseDescription, 20),
    MenuEntry_24("course_name_22", (void *)createCourseDescription, 21),
    MenuEntry_24("course_name_23", (void *)createCourseDescription, 22),
    MenuEntry_24("course_name_24", (void *)createCourseDescription, 23),
    MenuEntry_24("course_name_25", (void *)createCourseDescription, 24),
    MenuEntry_24("course_name_26", (void *)createCourseDescription, 25),
    MenuEntry_24("course_name_27", (void *)createCourseDescription, 26),
    MenuEntry_24("course_name_28", (void *)createCourseDescription, 27),
    MenuEntry_24("course_name_29", (void *)createCourseDescription, 28),
    MenuEntry_24("course_name_30", (void *)createCourseDescription, 29),
    MenuEntry_24("course_name_31", (void *)createCourseDescription, 30),
    MenuEntry_24("course_name_32", (void *)createCourseDescription, 31),
    MenuEntry_24("course_name_33", (void *)createCourseDescription, 32),
    MenuEntry_24("course_name_34", (void *)createCourseDescription, 33),
    MenuEntry_24("diagonal_in", (void *)createBlinkingCursor),
    MenuEntry_24("diagonal_out", (void *)createBlinkingFrame),
    MenuEntry_24("end_button", (void *)createUnlockedCourseBanner),
    MenuEntry_24("end_message", (void *)createUnlockedCourseItem),
    MenuEntry_24("flash_item", (void *)createFlashItem),
    MenuEntry_24("mark_easy_01", (void *)createCourseClearMark),
    MenuEntry_24("mark_easy_02", (void *)createCourseClearMark, 1),
    MenuEntry_24("mark_easy_03", (void *)createCourseClearMark, 2),
    MenuEntry_24("mark_easy_04", (void *)createCourseClearMark, 3),
    MenuEntry_24("mark_easy_05", (void *)createCourseClearMark, 4),
    MenuEntry_24("mark_easy_06", (void *)createCourseClearMark, 5),
    MenuEntry_24("mark_easy_07", (void *)createCourseClearMark, 6),
    MenuEntry_24("mark_easy_08", (void *)createCourseClearMark, 7),
    MenuEntry_24("mark_easy_09", (void *)createCourseClearMark, 8),
    MenuEntry_24("mark_easy_10", (void *)createCourseClearMark, 9),
    MenuEntry_24("mark_easy_11", (void *)createCourseClearMark, 10),
    MenuEntry_24("mark_easy_12", (void *)createCourseClearMark, 11),
    MenuEntry_24("mark_easy_13", (void *)createCourseClearMark, 12),
    MenuEntry_24("mark_easy_14", (void *)createCourseClearMark, 13),
    MenuEntry_24("mark_easy_15", (void *)createCourseClearMark, 14),
    MenuEntry_24("mark_easy_16", (void *)createCourseClearMark, 15),
    MenuEntry_24("mark_easy_17", (void *)createCourseClearMark, 16),
    MenuEntry_24("mark_easy_18", (void *)createCourseClearMark, 17),
    MenuEntry_24("mark_easy_19", (void *)createCourseClearMark, 18),
    MenuEntry_24("mark_easy_20", (void *)createCourseClearMark, 19),
    MenuEntry_24("mark_easy_21", (void *)createCourseClearMark, 20),
    MenuEntry_24("mark_easy_22", (void *)createCourseClearMark, 21),
    MenuEntry_24("mark_easy_23", (void *)createCourseClearMark, 22),
    MenuEntry_24("mark_easy_24", (void *)createCourseClearMark, 23),
    MenuEntry_24("mark_easy_25", (void *)createCourseClearMark, 24),
    MenuEntry_24("mark_easy_26", (void *)createCourseClearMark, 25),
    MenuEntry_24("mark_easy_27", (void *)createCourseClearMark, 26),
    MenuEntry_24("mark_easy_28", (void *)createCourseClearMark, 27),
    MenuEntry_24("mark_easy_29", (void *)createCourseClearMark, 28),
    MenuEntry_24("mark_easy_30", (void *)createCourseClearMark, 29),
    MenuEntry_24("mark_easy_31", (void *)createCourseClearMark, 30),
    MenuEntry_24("mark_easy_32", (void *)createCourseClearMark, 31),
    MenuEntry_24("mark_easy_33", (void *)createCourseClearMark, 32),
    MenuEntry_24("mark_easy_34", (void *)createCourseClearMark, 33),
    MenuEntry_24("mark_hard_01", (void *)createCourseClearMark, 0, 2),
    MenuEntry_24("mark_hard_02", (void *)createCourseClearMark, 1, 2),
    MenuEntry_24("mark_hard_03", (void *)createCourseClearMark, 2, 2),
    MenuEntry_24("mark_hard_04", (void *)createCourseClearMark, 3, 2),
    MenuEntry_24("mark_hard_05", (void *)createCourseClearMark, 4, 2),
    MenuEntry_24("mark_hard_06", (void *)createCourseClearMark, 5, 2),
    MenuEntry_24("mark_hard_07", (void *)createCourseClearMark, 6, 2),
    MenuEntry_24("mark_hard_08", (void *)createCourseClearMark, 7, 2),
    MenuEntry_24("mark_hard_09", (void *)createCourseClearMark, 8, 2),
    MenuEntry_24("mark_hard_10", (void *)createCourseClearMark, 9, 2),
    MenuEntry_24("mark_hard_11", (void *)createCourseClearMark, 10, 2),
    MenuEntry_24("mark_hard_12", (void *)createCourseClearMark, 11, 2),
    MenuEntry_24("mark_hard_13", (void *)createCourseClearMark, 12, 2),
    MenuEntry_24("mark_hard_14", (void *)createCourseClearMark, 13, 2),
    MenuEntry_24("mark_hard_15", (void *)createCourseClearMark, 14, 2),
    MenuEntry_24("mark_hard_16", (void *)createCourseClearMark, 15, 2),
    MenuEntry_24("mark_hard_17", (void *)createCourseClearMark, 16, 2),
    MenuEntry_24("mark_hard_18", (void *)createCourseClearMark, 17, 2),
    MenuEntry_24("mark_hard_19", (void *)createCourseClearMark, 18, 2),
    MenuEntry_24("mark_hard_20", (void *)createCourseClearMark, 19, 2),
    MenuEntry_24("mark_hard_21", (void *)createCourseClearMark, 20, 2),
    MenuEntry_24("mark_hard_22", (void *)createCourseClearMark, 21, 2),
    MenuEntry_24("mark_hard_23", (void *)createCourseClearMark, 22, 2),
    MenuEntry_24("mark_hard_24", (void *)createCourseClearMark, 23, 2),
    MenuEntry_24("mark_hard_25", (void *)createCourseClearMark, 24, 2),
    MenuEntry_24("mark_hard_26", (void *)createCourseClearMark, 25, 2),
    MenuEntry_24("mark_hard_27", (void *)createCourseClearMark, 26, 2),
    MenuEntry_24("mark_hard_28", (void *)createCourseClearMark, 27, 2),
    MenuEntry_24("mark_hard_29", (void *)createCourseClearMark, 28, 2),
    MenuEntry_24("mark_hard_30", (void *)createCourseClearMark, 29, 2),
    MenuEntry_24("mark_hard_31", (void *)createCourseClearMark, 30, 2),
    MenuEntry_24("mark_hard_32", (void *)createCourseClearMark, 31, 2),
    MenuEntry_24("mark_hard_33", (void *)createCourseClearMark, 32, 2),
    MenuEntry_24("mark_hard_34", (void *)createCourseClearMark, 33, 2),
    MenuEntry_24("mark_normal_01", (void *)createCourseClearMark, 0, 1),
    MenuEntry_24("mark_normal_02", (void *)createCourseClearMark, 1, 1),
    MenuEntry_24("mark_normal_03", (void *)createCourseClearMark, 2, 1),
    MenuEntry_24("mark_normal_04", (void *)createCourseClearMark, 3, 1),
    MenuEntry_24("mark_normal_05", (void *)createCourseClearMark, 4, 1),
    MenuEntry_24("mark_normal_06", (void *)createCourseClearMark, 5, 1),
    MenuEntry_24("mark_normal_07", (void *)createCourseClearMark, 6, 1),
    MenuEntry_24("mark_normal_08", (void *)createCourseClearMark, 7, 1),
    MenuEntry_24("mark_normal_09", (void *)createCourseClearMark, 8, 1),
    MenuEntry_24("mark_normal_10", (void *)createCourseClearMark, 9, 1),
    MenuEntry_24("mark_normal_11", (void *)createCourseClearMark, 10, 1),
    MenuEntry_24("mark_normal_12", (void *)createCourseClearMark, 11, 1),
    MenuEntry_24("mark_normal_13", (void *)createCourseClearMark, 12, 1),
    MenuEntry_24("mark_normal_14", (void *)createCourseClearMark, 13, 1),
    MenuEntry_24("mark_normal_15", (void *)createCourseClearMark, 14, 1),
    MenuEntry_24("mark_normal_16", (void *)createCourseClearMark, 15, 1),
    MenuEntry_24("mark_normal_17", (void *)createCourseClearMark, 16, 1),
    MenuEntry_24("mark_normal_18", (void *)createCourseClearMark, 17, 1),
    MenuEntry_24("mark_normal_19", (void *)createCourseClearMark, 18, 1),
    MenuEntry_24("mark_normal_20", (void *)createCourseClearMark, 19, 1),
    MenuEntry_24("mark_normal_21", (void *)createCourseClearMark, 20, 1),
    MenuEntry_24("mark_normal_22", (void *)createCourseClearMark, 21, 1),
    MenuEntry_24("mark_normal_23", (void *)createCourseClearMark, 22, 1),
    MenuEntry_24("mark_normal_24", (void *)createCourseClearMark, 23, 1),
    MenuEntry_24("mark_normal_25", (void *)createCourseClearMark, 24, 1),
    MenuEntry_24("mark_normal_26", (void *)createCourseClearMark, 25, 1),
    MenuEntry_24("mark_normal_27", (void *)createCourseClearMark, 26, 1),
    MenuEntry_24("mark_normal_28", (void *)createCourseClearMark, 27, 1),
    MenuEntry_24("mark_normal_29", (void *)createCourseClearMark, 28, 1),
    MenuEntry_24("mark_normal_30", (void *)createCourseClearMark, 29, 1),
    MenuEntry_24("mark_normal_31", (void *)createCourseClearMark, 30, 1),
    MenuEntry_24("mark_normal_32", (void *)createCourseClearMark, 31, 1),
    MenuEntry_24("mark_normal_33", (void *)createCourseClearMark, 32, 1),
    MenuEntry_24("mark_normal_34", (void *)createCourseClearMark, 33, 1),
    MenuEntry_24("mark_pro_01", (void *)createCourseClearMark, 0, 3),
    MenuEntry_24("mark_pro_02", (void *)createCourseClearMark, 1, 3),
    MenuEntry_24("mark_pro_03", (void *)createCourseClearMark, 2, 3),
    MenuEntry_24("mark_pro_04", (void *)createCourseClearMark, 3, 3),
    MenuEntry_24("mark_pro_05", (void *)createCourseClearMark, 4, 3),
    MenuEntry_24("mark_pro_06", (void *)createCourseClearMark, 5, 3),
    MenuEntry_24("mark_pro_07", (void *)createCourseClearMark, 6, 3),
    MenuEntry_24("mark_pro_08", (void *)createCourseClearMark, 7, 3),
    MenuEntry_24("mark_pro_09", (void *)createCourseClearMark, 8, 3),
    MenuEntry_24("mark_pro_10", (void *)createCourseClearMark, 9, 3),
    MenuEntry_24("mark_pro_11", (void *)createCourseClearMark, 10, 3),
    MenuEntry_24("mark_pro_12", (void *)createCourseClearMark, 11, 3),
    MenuEntry_24("mark_pro_13", (void *)createCourseClearMark, 12, 3),
    MenuEntry_24("mark_pro_14", (void *)createCourseClearMark, 13, 3),
    MenuEntry_24("mark_pro_15", (void *)createCourseClearMark, 14, 3),
    MenuEntry_24("mark_pro_16", (void *)createCourseClearMark, 15, 3),
    MenuEntry_24("mark_pro_17", (void *)createCourseClearMark, 16, 3),
    MenuEntry_24("mark_pro_18", (void *)createCourseClearMark, 17, 3),
    MenuEntry_24("mark_pro_19", (void *)createCourseClearMark, 18, 3),
    MenuEntry_24("mark_pro_20", (void *)createCourseClearMark, 19, 3),
    MenuEntry_24("mark_pro_21", (void *)createCourseClearMark, 20, 3),
    MenuEntry_24("mark_pro_22", (void *)createCourseClearMark, 21, 3),
    MenuEntry_24("mark_pro_23", (void *)createCourseClearMark, 22, 3),
    MenuEntry_24("mark_pro_24", (void *)createCourseClearMark, 23, 3),
    MenuEntry_24("mark_pro_25", (void *)createCourseClearMark, 24, 3),
    MenuEntry_24("mark_pro_26", (void *)createCourseClearMark, 25, 3),
    MenuEntry_24("mark_pro_27", (void *)createCourseClearMark, 26, 3),
    MenuEntry_24("mark_pro_28", (void *)createCourseClearMark, 27, 3),
    MenuEntry_24("mark_pro_29", (void *)createCourseClearMark, 28, 3),
    MenuEntry_24("mark_pro_30", (void *)createCourseClearMark, 29, 3),
    MenuEntry_24("mark_pro_31", (void *)createCourseClearMark, 30, 3),
    MenuEntry_24("mark_pro_32", (void *)createCourseClearMark, 31, 3),
    MenuEntry_24("mark_pro_33", (void *)createCourseClearMark, 32, 3),
    MenuEntry_24("mark_pro_34", (void *)createCourseClearMark, 33, 3),
    MenuEntry_24("mpeg", (void *)createButton),
    MenuEntry_24("mpeg_class", (void *)createSecondButton),
    MenuEntry_24("mpeg_course", (void *)createFirstButton),
    MenuEntry_24("my_name", (void *)createPortNameItem),
    MenuEntry_24("prize_easy_a", (void *)createCoursePrize, 0, 6),
    MenuEntry_24("prize_easy_b", (void *)createCoursePrize, 6, 12),
    MenuEntry_24("prize_easy_c", (void *)createCoursePrize, 12, 18),
    MenuEntry_24("prize_easy_d", (void *)createCoursePrize, 18, 24),
    MenuEntry_24("prize_easy_e", (void *)createCoursePrize, 24, 29),
    MenuEntry_24("prize_easy_f", (void *)createCoursePrize, 29, 34),
    MenuEntry_24("prize_hard_a", (void *)createCoursePrize, 0, 6, 2),
    MenuEntry_24("prize_hard_b", (void *)createCoursePrize, 6, 12, 2),
    MenuEntry_24("prize_hard_c", (void *)createCoursePrize, 12, 18, 2),
    MenuEntry_24("prize_hard_d", (void *)createCoursePrize, 18, 24, 2),
    MenuEntry_24("prize_hard_e", (void *)createCoursePrize, 24, 29, 2),
    MenuEntry_24("prize_hard_f", (void *)createCoursePrize, 29, 34, 2),
    MenuEntry_24("prize_normal_a", (void *)createCoursePrize, 0, 6, 1),
    MenuEntry_24("prize_normal_b", (void *)createCoursePrize, 6, 12, 1),
    MenuEntry_24("prize_normal_c", (void *)createCoursePrize, 12, 18, 1),
    MenuEntry_24("prize_normal_d", (void *)createCoursePrize, 18, 24, 1),
    MenuEntry_24("prize_normal_e", (void *)createCoursePrize, 24, 29, 1),
    MenuEntry_24("prize_normal_f", (void *)createCoursePrize, 29, 34, 1),
};

extern const int arcadePageRecordCount;

} // namespace gt2k_menu

namespace gt2k_menu {

extern int linkFramesLeft;

static inline CourseRanks *courseRanks() {
    return reinterpret_cast<CourseRanks *>(reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x23510);
}

static inline EventTimeSet *arcadeEventTimes() {
    return reinterpret_cast<EventTimeSet *>(
        reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x23bb8);
}

static inline const GroupedRecords *arcadeCourses() {
    return reinterpret_cast<const GroupedRecords *>(getCourseDatabase());
}

static inline int allCoursesOpen() {
    int open = 0;
    if (courseRanks()->meetsFirst() || courseRanks()->meetsSecond() ||
        courseRanks()->meetsThird() || arcadeProgress()->courseLevel >= 6) {
        open = 1;
    }
    return open;
}

typedef int (*ArcadeItemSelector)(void *);

Item *createButton(ArcadeControl *, const void *arg, int, const void *data) {
    return new MpegImage(data, arg);
}

void createFirstButton(ArcadeControl *page, const void *arg, int index, const void *data) {
    page->firstButton = createButton(page, arg, index, data);
}

void createSecondButton(ArcadeControl *page, const void *arg, int index, const void *data) {
    page->secondButton = createButton(page, arg, index, data);
}

int queryLocalPort(int slot) {
    return localPortIndex(slot);
}

Item *createPortNameItem(void *control, PageResources *resources) {
    CallbackItem *item = new CallbackItem(8, reinterpret_cast<ArcadeItemSelector>(queryLocalPort), control);
    item->setItem(resources->hiddenChild("namea"), resources, 0);
    item->setItem(resources->hiddenChild("nameb"), resources, 1);
    item->setItem(resources->hiddenChild("namec"), resources, 2);
    item->setItem(resources->hiddenChild("named"), resources, 3);
    item->setItem(resources->hiddenChild("namee"), resources, 4);
    item->setItem(resources->hiddenChild("namef"), resources, 5);
    item->setItem(resources->hiddenChild("nameg"), resources, 6);
    item->setItem(resources->hiddenChild("nameh"), resources, 7);
    return reinterpret_cast<Item *>(item);
}

int elapsedMenuSeconds() {
    const int framesPerSecond = VideoFrameRate;
    int frames = linkFramesLeft;
    if (frames > 0 && frames < 9 * framesPerSecond)
        return frames / framesPerSecond;
    return 10;
}

Item *createCountdownItem(void *control, PageResources *resources) {
    CallbackItem *item = new CallbackItem(11, reinterpret_cast<ArcadeItemSelector>(elapsedMenuSeconds), control);
    item->setItem(resources->hiddenChild("count_0"), resources, 0);
    item->setItem(resources->hiddenChild("count_1"), resources, 1);
    item->setItem(resources->hiddenChild("count_2"), resources, 2);
    item->setItem(resources->hiddenChild("count_3"), resources, 3);
    item->setItem(resources->hiddenChild("count_4"), resources, 4);
    item->setItem(resources->hiddenChild("count_5"), resources, 5);
    item->setItem(resources->hiddenChild("count_6"), resources, 6);
    item->setItem(resources->hiddenChild("count_7"), resources, 7);
    item->setItem(resources->hiddenChild("count_8"), resources, 8);
    item->setItem(resources->hiddenChild("count_9"), resources, 9);
    item->setItem(resources->hiddenChild("count_none"), resources, 10);
    return reinterpret_cast<Item *>(item);
}

Item *createConnectStatus(void *, const void *resources, int, const void *rect) {
    return new ConnectStatus(rect, resources);
}

Item *createBlinkingCursor(void *, unsigned int resources, int, unsigned int rect) {
    int texture = reinterpret_cast<int>(findPageItemResourceTexture__FUiUi(resources, rect));
    Item *item = new Item(static_cast<int>(rect), texture);
    startTransitiveScript(item, g_arcadeCursorAnim);
    return item;
}

Item *createBlinkingFrame(void *, unsigned int resources, int, unsigned int rect) {
    int texture = reinterpret_cast<int>(findPageItemResourceTexture__FUiUi(resources, rect));
    Item *item = new Item(static_cast<int>(rect), texture);
    startTransitiveScript(item, g_arcadeFrameAnim);
    return item;
}

} // namespace gt2k_menu

extern "C" {
extern const gt2k_menu::MenuCommand g_courseUnlockAnim[3] = {
    { gt2k_menu::MenuCommand::FadeColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 10.0f, 0.1f }, 1 },
    { gt2k_menu::MenuCommand::FadeColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, -2.5f, 0.4f }, 1 },
    { gt2k_menu::MenuCommand::Jump, { -2 }, 0, 0, { 0.0f }, 0 },
};
}

namespace gt2k_menu {

Item *createUnlockedCourseBanner(void *, const void *resources, int, const void *rect) {
    if (!allCoursesOpen()) {
        return 0;
    }
    Item *item = new Item(rect, resources);
    startTransitiveScript(item, g_courseUnlockAnim);
    return item;
}

Item *createUnlockedCourseItem(void *, const void *resources, int, const void *rect) {
    if (!allCoursesOpen()) {
        return 0;
    }
    return new Item(rect, resources);
}

Item *createCourseMini(void *, void *resources, int, void *rect, int course) {
    const char *name = reinterpret_cast<const char *>(
        arcadeCourses()->compactKey(course, reinterpret_cast<int>("SINGLE_RACE")));
    int level = arcadeCourses()->compactField6(course, reinterpret_cast<int>("SINGLE_RACE"));
    if (arcadeProgress()->courseLevel < level) {
        return 0;
    }
    char text[64];
    pdistd::sprintf(text, "%s_mini", name);
    return new Item(text, resources, rect);
}

Item *createCourseDescription(void *, void *resources, int, void *rect, int course) {
    const char *name = reinterpret_cast<const char *>(
        arcadeCourses()->compactKey(course, reinterpret_cast<int>("SINGLE_RACE")));
    int level = arcadeCourses()->compactField6(course, reinterpret_cast<int>("SINGLE_RACE"));
    if (arcadeProgress()->courseLevel < level) {
        return 0;
    }
    char text[64];
    pdistd::sprintf(text, "%s_doc", name);
    return new Item(text, resources, rect);
}

extern const int arcadePageRecordCount = 234;

Item *createCourseClearMark(void *, void *resources, int, void *rect, int course, int difficulty) {
    const char *mark = 0;
    int cleared = 0;
    unsigned long key = carDatabaseKey(reinterpret_cast<const char *>(
        arcadeCourses()->compactKey(course, reinterpret_cast<int>("SINGLE_RACE"))));
    EventTimeSet *times = arcadeEventTimes();
    switch (difficulty) {
    case 0:
        mark = "clear_easy";
        if (times->bestRank("AECT0001", key) == 0 || times->bestRank("ANCT0001", key) == 0 ||
            times->bestRank("AHCT0001", key) == 0) {
            cleared = 1;
        }
        break;
    case 1:
        mark = "clear_normal";
        if (times->bestRank("ANCT0001", key) == 0 || times->bestRank("AHCT0001", key) == 0) {
            cleared = 1;
        }
        break;
    case 2:
        mark = "clear_hard";
        if (times->bestRank("AHCT0001", key) == 0) {
            cleared = 1;
        }
        break;
    }
    if (!cleared) {
        return 0;
    }
    return new Item(mark, resources, rect);
}

static inline void setPrizeColor(Item *item, int corner, const MenuColor &color) {
    reinterpret_cast<MenuColor *>(item->m_colors[corner])->copyFrom(&color);
}

static inline void setPrizeColorPacked(Item *item, unsigned int rgba) {
    setPrizeColor(item, 0, MenuColor(rgba));
    setPrizeColor(item, 1, MenuColor(rgba));
    setPrizeColor(item, 2, MenuColor(rgba));
    setPrizeColor(item, 3, MenuColor(rgba));
}

Item *createCoursePrize(void *, void *resources, int, void *rect, int first, int limit, int difficulty) {
    const char *name = 0;
    EventTimeSet *times = arcadeEventTimes();
    int cleared = 0;
    int i;
    switch (difficulty) {
    case 0:
        name = "prize_item_easy";
        for (i = first; i < limit; ++i) {
            unsigned long key = carDatabaseKey(reinterpret_cast<const char *>(
                arcadeCourses()->compactKey(i, reinterpret_cast<int>("SINGLE_RACE"))));
            if (times->bestRank("AECT0001", key) != 0 &&
                times->bestRank("ANCT0001", key) != 0 &&
                times->bestRank("AHCT0001", key) != 0) break;
        }
        cleared = i >= limit;
        break;
    case 1:
        name = "prize_item_normal";
        for (i = first; i < limit; ++i) {
            unsigned long key = carDatabaseKey(reinterpret_cast<const char *>(
                arcadeCourses()->compactKey(i, reinterpret_cast<int>("SINGLE_RACE"))));
            if (times->bestRank("ANCT0001", key) != 0 &&
                times->bestRank("AHCT0001", key) != 0) break;
        }
        cleared = i >= limit;
        break;
    case 2:
        name = "prize_item_hard";
        for (i = first; i < limit; ++i) {
            unsigned long key = carDatabaseKey(reinterpret_cast<const char *>(
                arcadeCourses()->compactKey(i, reinterpret_cast<int>("SINGLE_RACE"))));
            if (times->bestRank("AHCT0001", key) != 0) break;
        }
        cleared = i >= limit;
        break;
    }
    if (cleared) {
        Item *item = new Item(name, resources, rect);
        startTransitiveScript(item, g_arcadePrizeAnim);
        return item;
    }
    Item *item = new Item(name, resources, rect);
    setPrizeColorPacked(item, 0x20808080);
    return item;
}

} // namespace gt2k_menu

extern "C" {
const gt2k_menu::MenuCommand g_arcadePrizeAnim[3] = {
    { gt2k_menu::MenuCommand::FadeColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 20.0f, 0.05f }, 1 },
    { gt2k_menu::MenuCommand::FadeColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, -5.0f, 0.2f }, 1 },
    { gt2k_menu::MenuCommand::Jump, { -2 }, 0, 0, { 0.0f }, 0 },
};
}
__asm__(".globl g_arcadeFrameAnim\n.globl g_arcadeCursorAnim");
