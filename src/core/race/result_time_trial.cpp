#include "core/menu/records_menu_arg.h"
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

void ResultTimeTrial::setTrialIndex(int index) {
    trialIndex = index;
}

int ResultTimeTrial::computeRank(ResultContext *context) {
    unsigned char *entry = reinterpret_cast<unsigned char *>(context->standings->cars[carIndex]);
    unsigned int time = *reinterpret_cast<unsigned int *>(entry + 0x220);
    return gt2k_game::getGameStatus()->compulsoryRecords.findTimeRank(trialIndex, time);
}
