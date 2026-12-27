#include "core/hud/race_lap_time.h"
#include "core/menu/records_menu_arg.h"
#include <string.h>
#include <new>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/pause_menu.h"
#include "core/race/result_bars.h"
#include "race_result.h"

struct RaceCompetitor {
    unsigned char reserved[0x210];
    RaceLapTime lapTime;
};

void ResultFreeRun::initialize(ResultContext *context, int replay) {
    ResultImplementRecords::initialize(context, replay);
    initialDelay = 0.1f;
    displayDuration = 15.0f;
}

void ResultFreeRun::setCourseName(const char *name) {
    if (name)
        strcpy(courseName, name);
    else
        courseName[0] = '\0';
}

int ResultFreeRun::computeRank(ResultContext *context) {
    TimeAttackRecordSet *records = &gt2k_game::getGameStatus()->freeTTRecords;
    return records->findTimeRank(courseName, recordTime(context));
}

unsigned int ResultFreeRun::recordTime(const ResultContext *context) const {
    return context->standings->cars[carIndex]->lapTime.getBestTime(-1);
}
