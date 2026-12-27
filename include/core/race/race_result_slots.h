#ifndef CORE_RACE_RACE_RESULT_SLOTS_H
#define CORE_RACE_RACE_RESULT_SLOTS_H

#include "core/system/virtual_slot.h"

// The result screens of the race modes share one interface.
extern "C" {
void slot___tf15ResultTimeTrial() __asm__("__tf15ResultTimeTrial");
void slot_destroyResultTimeTrial() __asm__("destroyResultTimeTrial");
void slot_initialize__22ResultImplementRecordsP13ResultContexti() __asm__("initialize__22ResultImplementRecordsP13ResultContexti");
void slot_reset__22ResultImplementRecords() __asm__("reset__22ResultImplementRecords");
void slot_updateRecords__17ResultRecordsViewP13ResultContextP7Control() __asm__("updateRecords__17ResultRecordsViewP13ResultContextP7Control");
void slot_draw__14RecordsReadoutP12SpeedContextPv() __asm__("draw__14RecordsReadoutP12SpeedContextPv");
void slot_carFinished__14RaceResultBaseP13ResultContexti() __asm__("carFinished__14RaceResultBaseP13ResultContexti");
void slot_finishAndRank__17ResultRecordsViewP13ResultContext() __asm__("finishAndRank__17ResultRecordsViewP13ResultContext");
void slot_ownsCar__C14RaceResultBasei() __asm__("ownsCar__C14RaceResultBasei");
void slot_computeTimeTrialRank__17ResultRecordsViewP13ResultContext() __asm__("computeTimeTrialRank__17ResultRecordsViewP13ResultContext");
void slot_drawRecordTime__FP13RecordReadoutP12SpeedContext() __asm__("drawRecordTime__FP13RecordReadoutP12SpeedContext");
void slot_recordTime__C22ResultImplementRecordsPC13ResultContext() __asm__("recordTime__C22ResultImplementRecordsPC13ResultContext");
void slot_recordHeading__C17ResultRecordsView() __asm__("recordHeading__C17ResultRecordsView");
void slot___tf17ResultMachineTest() __asm__("__tf17ResultMachineTest");
void slot_destroyResultMachineTest() __asm__("destroyResultMachineTest");
void slot_computeMachineTestRank__17ResultRecordsViewP13ResultContext() __asm__("computeMachineTestRank__17ResultRecordsViewP13ResultContext");
void slot_computeRank__19MachineTestRankViewP13ResultContext() __asm__("computeRank__19MachineTestRankViewP13ResultContext");
void slot_drawMachineRecord__FP14MachineReadoutP12SpeedContext() __asm__("drawMachineRecord__FP14MachineReadoutP12SpeedContext");
void slot_courseHeading__C17ResultRecordsView() __asm__("courseHeading__C17ResultRecordsView");
void slot___tf13ResultFreeRun() __asm__("__tf13ResultFreeRun");
void slot_destroyResultFreeRun() __asm__("destroyResultFreeRun");
void slot_initialize__13ResultFreeRunP13ResultContexti() __asm__("initialize__13ResultFreeRunP13ResultContexti");
void slot_computeFreeRunRank__17ResultRecordsViewP13ResultContext() __asm__("computeFreeRunRank__17ResultRecordsViewP13ResultContext");
void slot_bestLapTime__C13ResultFreeRunPC13ResultContext() __asm__("bestLapTime__C13ResultFreeRunPC13ResultContext");
void slot___tf12ResultArcade() __asm__("__tf12ResultArcade");
void slot_destroyResultArcade() __asm__("destroyResultArcade");
void slot_initialize__12ResultArcadeP13ResultContexti() __asm__("initialize__12ResultArcadeP13ResultContexti");
void slot_resetPanel__16ResultArcadeView() __asm__("resetPanel__16ResultArcadeView");
void slot_advance__12ResultArcadeP13ResultContext() __asm__("advance__12ResultArcadeP13ResultContext");
void slot_drawPanel__16ResultArcadeViewP7Surface() __asm__("drawPanel__16ResultArcadeViewP7Surface");
void slot_buildRanking__12ResultArcadeP13ResultContext() __asm__("buildRanking__12ResultArcadeP13ResultContext");
void slot_showPanel__16ResultArcadeView() __asm__("showPanel__16ResultArcadeView");
void slot_advanceArcade__16ResultArcadeViewP13ResultContexti() __asm__("advanceArcade__16ResultArcadeViewP13ResultContexti");
void slot_updateRaceResultRow() __asm__("updateRaceResultRow");
void slot___tf18ResultChampionship() __asm__("__tf18ResultChampionship");
void slot_destroyResultChampionship() __asm__("destroyResultChampionship");
void slot_initialize__18ResultChampionshipP13ResultContexti() __asm__("initialize__18ResultChampionshipP13ResultContexti");
void slot_advance__18ChampionshipResultP13ResultContextP7Control() __asm__("advance__18ChampionshipResultP13ResultContextP7Control");
}

#endif
