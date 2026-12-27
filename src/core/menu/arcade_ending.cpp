#include "core/garage/course_ranks.h"
#include "core/menu/named_entry.h"
#include "core/menu/records_menu_arg.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"

int allArcadeEasyCompleted(unsigned int param_0);
int allArcadeNormalCompleted(unsigned int param_0);
int allArcadeHardCompleted(unsigned int param_0);
int allArcadeProCompleted(unsigned int param_0);

namespace gt2k_menu {

int returnOne();
int hasAdvancedEnding();
const char *endingLockMessage();

extern NamedEntry<EndingMessage> g_endingMessages[];
extern EndingTest g_endingTests[2];

extern const int arcadePageBindingCount = 1;

NamedTable<EndingTest> g_endingTestTables[1] = {
    NamedTable<EndingTest>("ar/select_ending", g_endingTests, 2),
};

NamedEntry<EndingMessage> g_endingMessages[1] = {
    NamedEntry<EndingMessage>("ar/select_ending", endingLockMessage),
};

extern const int arcadePageActionCount = 1;

EndingTest g_endingTests[2] = {returnOne, hasAdvancedEnding};

static inline CourseRanks *courseRanks() {
    unsigned char *status = reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus());
    return reinterpret_cast<CourseRanks *>(status + 0x23510);
}

static inline unsigned int endingRecords() {
    return reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()) + 0x23bb8;
}

int returnOne() {
    return 1;
}

int hasAdvancedEnding() {
    int unlocked = 0;
    if (courseRanks()->meetsSecond() || courseRanks()->meetsThird() ||
        allArcadeNormalCompleted(endingRecords()) || allArcadeHardCompleted(endingRecords()) ||
        allArcadeProCompleted(endingRecords()))
        unlocked = 1;
    return unlocked;
}

const char *endingLockMessage() {
    int unlocked = 0;
    if (courseRanks()->meetsFirst() || courseRanks()->meetsSecond() ||
        courseRanks()->meetsThird() || allArcadeEasyCompleted(endingRecords()) ||
        allArcadeNormalCompleted(endingRecords()) || allArcadeHardCompleted(endingRecords()) ||
        allArcadeProCompleted(endingRecords()))
        unlocked = 1;
    const char *message = 0;
    if (!unlocked)
        message = "ar/cannot_ending";
    return message;
}

} // namespace gt2k_menu
