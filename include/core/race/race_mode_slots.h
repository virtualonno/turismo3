#ifndef CORE_RACE_RACE_MODE_SLOTS_H
#define CORE_RACE_RACE_MODE_SLOTS_H

#include "core/system/virtual_slot.h"
#include "gt3/edition.h"
#include "gt3/edition_bindings.h"

// Every race mode shares one interface; a mode replaces the slots it handles itself.
extern "C" {
void slot___tf9RaceBasic() __asm__("__tf9RaceBasic");
void slot_race_basic_dtor__FPvi() __asm__("race_basic_dtor__FPvi");
void slot_update__8RaceBase() __asm__("update__8RaceBase");
void slot_drawRacePs2BaseFrame__FPvi() __asm__("drawRacePs2BaseFrame__FPvi");
void slot_prepareRacePs2BaseCourseFrame__FPv() __asm__("prepareRacePs2BaseCourseFrame__FPv");
void slot_menuMemory__8RaceBase() __asm__("menuMemory__8RaceBase");
void slot_raceBaseDefaultQuery() __asm__("raceBaseDefaultQuery");
void slot_cameras__8RaceBase() __asm__("cameras__8RaceBase");
void slot_fillReplayHeader__12RecordedRaceP12ReplayHeader() __asm__("fillReplayHeader__12RecordedRaceP12ReplayHeader");
void slot_race_basic_init__FPvi() __asm__("race_basic_init__FPvi");
void slot_prepareGhosts__8RaceBase() __asm__("prepareGhosts__8RaceBase");
void slot_replaySize__8RaceBase() __asm__("replaySize__8RaceBase");
void slot_saveRaceBaseReplay__FPvT0() __asm__("saveRaceBaseReplay__FPvT0");
void slot_fillRaceReplaySummary() __asm__("fillRaceReplaySummary");
void slot_loadReplay__8RaceBasePv() __asm__("loadReplay__8RaceBasePv");
void slot_saveReplayInput__8RaceBasePv() __asm__("saveReplayInput__8RaceBasePv");
void slot_replayInputSize__8RaceBase() __asm__("replayInputSize__8RaceBase");
void slot_ghostSize__8RaceBase() __asm__("ghostSize__8RaceBase");
void slot_saveRaceBaseGhostReplay__FPvT0() __asm__("saveRaceBaseGhostReplay__FPvT0");
void slot_fillTrialReplaySummary() __asm__("fillTrialReplaySummary");
void slot_loadGhostCar__8RaceBasePv() __asm__("loadGhostCar__8RaceBasePv");
void slot_loadGhostInput__8RaceBasePv() __asm__("loadGhostInput__8RaceBasePv");
void slot_saveGhostInput__8RaceBasePv() __asm__("saveGhostInput__8RaceBasePv");
void slot_raceBaseQuery22__FPC8RaceBase() __asm__("raceBaseQuery22__FPC8RaceBase");
void slot_keepRecord__8RaceBase() __asm__("keepRecord__8RaceBase");
void slot_className__9RaceBasic() __asm__("className__9RaceBasic");
void slot_playerControl__8RaceBase() __asm__("playerControl__8RaceBase");
void slot_getDefaultRaceInput() __asm__("getDefaultRaceInput");
void slot_pollRaceScene__FPc() __asm__("pollRaceScene__FPc");
void slot_race_basic_update__FPvf() __asm__("race_basic_update__FPvf");
void slot_updateRacePs2BaseFrame__FPv() __asm__("updateRacePs2BaseFrame__FPv");
void slot_race_basic_handle_pause__FPv() __asm__("race_basic_handle_pause__FPv");
void slot_racePs2BaseUpdateNoop() __asm__("racePs2BaseUpdateNoop");
void slot_postRaceFinishEvents__FPv() __asm__("postRaceFinishEvents__FPv");
void slot_requestRacePs2BaseStop__FPv() __asm__("requestRacePs2BaseStop__FPv");
void slot_stop__8RaceBasei() __asm__("stop__8RaceBasei");
void slot_race_basic_finalize__FPv() __asm__("race_basic_finalize__FPv");
void slot_startRacePs2BaseSound__FPv() __asm__("startRacePs2BaseSound__FPv");
void slot_pauseRacePs2BaseSound__FPv() __asm__("pauseRacePs2BaseSound__FPv");
void slot_waitRaceFrame__FPv() __asm__("waitRaceFrame__FPv");
void slot_fitTires__8RaceBase() __asm__("fitTires__8RaceBase");
void slot_racePlayerEntryLeafFlag__FUi() __asm__("racePlayerEntryLeafFlag__FUi");
void slot_restartRacePs2BaseIfRequested__FPv() __asm__("restartRacePs2BaseIfRequested__FPv");
void slot_racePs2BaseNoop() __asm__("racePs2BaseNoop");
void slot_drawScene__12RaceViewportP7Surface() __asm__("drawScene__12RaceViewportP7Surface");
void slot_race_basic_render_overlay__FPvi() __asm__("race_basic_render_overlay__FPvi");
void slot_processBasicRaceCourse__FP9RaceBasicPv() __asm__("processBasicRaceCourse__FP9RaceBasicPv");
void slot_drawViewport__12RaceViewportP7Surfaceif() __asm__("drawViewport__12RaceViewportP7Surfaceif");
void slot_drawRaceScene__FP13RaceSceneView() __asm__("drawRaceScene__FP13RaceSceneView");
void slot_drawShadows__15RaceScenePassesP7Surfacei() __asm__("drawShadows__15RaceScenePassesP7Surfacei");
void slot_drawCars__15RaceScenePassesP7Surfaceiif() __asm__("drawCars__15RaceScenePassesP7Surfaceiif");
void slot_drawReflections__15RaceScenePassesP7Surface() __asm__("drawReflections__15RaceScenePassesP7Surface");
void slot_drawCarMeters__15RaceScenePasses() __asm__("drawCarMeters__15RaceScenePasses");
void slot_drawMirror__10RaceMirrorP7Surfacei() __asm__("drawMirror__10RaceMirrorP7Surfacei");
void slot_drawCourseFlares__15RaceScenePasses() __asm__("drawCourseFlares__15RaceScenePasses");
void slot___tf24RaceBasicWithRaceDisplay() __asm__("__tf24RaceBasicWithRaceDisplay");
void slot_race_basic_with_race_display_dtor__FPvi() __asm__("race_basic_with_race_display_dtor__FPvi");
void slot___tf16RaceSinglePlayer() __asm__("__tf16RaceSinglePlayer");
void slot_race_single_player_dtor__FPvi() __asm__("race_single_player_dtor__FPvi");
void slot_race_single_player_init__FPvi() __asm__("race_single_player_init__FPvi");
void slot_loadSinglePlayerReplay__FPvPUc() __asm__("loadSinglePlayerReplay__FPvPUc");
void slot_resetSinglePlayerReplay__FPv() __asm__("resetSinglePlayerReplay__FPv");
void slot_className__16RaceSinglePlayer() __asm__("className__16RaceSinglePlayer");
void slot_settings__17SinglePlayerState() __asm__("settings__17SinglePlayerState");
void slot_singlePlayerModeSlotOrInput__FUiUl() __asm__("singlePlayerModeSlotOrInput__FUiUl");
void slot_race_single_player_update__FPvf() __asm__("race_single_player_update__FPvf");
void slot___tf16RaceFreePractice() __asm__("__tf16RaceFreePractice");
void slot_race_free_practice_dtor__FPvi() __asm__("race_free_practice_dtor__FPvi");
void slot_race_free_practice_init__FPvi() __asm__("race_free_practice_init__FPvi");
void slot_className__16RaceFreePractice() __asm__("className__16RaceFreePractice");
void slot_race_free_practice_setup_entries__FPv() __asm__("race_free_practice_setup_entries__FPv");
void slot___tf10RaceArcade() __asm__("__tf10RaceArcade");
void slot_race_arcade_dtor__FPvi() __asm__("race_arcade_dtor__FPvi");
void slot_race_arcade_init__FPvi() __asm__("race_arcade_init__FPvi");
void slot_className__10RaceArcade() __asm__("className__10RaceArcade");
void slot_updateArcadeOverlay__FPv() __asm__("updateArcadeOverlay__FPv");
void slot___tf16RaceChampionship() __asm__("__tf16RaceChampionship");
void slot_destroyChampionshipMode__FPvi() __asm__("destroyChampionshipMode__FPvi");
void slot_setupChampionship__FPvi() __asm__("setupChampionship__FPvi");
void slot_className__16RaceChampionship() __asm__("className__16RaceChampionship");
void slot_updateChampionshipOverlay__FPv() __asm__("updateChampionshipOverlay__FPv");
void slot___tf13RaceTimeTrial() __asm__("__tf13RaceTimeTrial");
void slot_destroyTimeTrialMode__FPvi() __asm__("destroyTimeTrialMode__FPvi");
void slot_setupTimeTrial__FPvi() __asm__("setupTimeTrial__FPvi");
void slot_reportSolitaireGhosts__FP21SolitaireSessionState() __asm__("reportSolitaireGhosts__FP21SolitaireSessionState");
void slot_startSolitaireSlotA__FPvT0() __asm__("startSolitaireSlotA__FPvT0");
void slot_saveTrialReplay__FP16BattleReplayHostP16BattleReplayFile() __asm__("saveTrialReplay__FP16BattleReplayHostP16BattleReplayFile");
void slot_saveSolitaireSlotA__FPvT0() __asm__("saveSolitaireSlotA__FPvT0");
void slot_resetSolitaireReplayA__FPv() __asm__("resetSolitaireReplayA__FPv");
void slot_startSolitaireSlotB__FPvT0() __asm__("startSolitaireSlotB__FPvT0");
void slot_commitSolitaireReplay__FPvT0() __asm__("commitSolitaireReplay__FPvT0");
void slot_saveSolitaireSlotB__FPvT0() __asm__("saveSolitaireSlotB__FPvT0");
void slot_resetSolitaireReplayB__FPv() __asm__("resetSolitaireReplayB__FPv");
void slot_className__13RaceTimeTrial() __asm__("className__13RaceTimeTrial");
void slot_solitaireSlotPtr__FPv() __asm__("solitaireSlotPtr__FPv");
void slot_solitaireSlotById__FPvi() __asm__("solitaireSlotById__FPvi");
void slot_update__12SolitaireRunf() __asm__("update__12SolitaireRunf");
void slot_finalizeSolitaireRace__FP13RaceSolitaire() __asm__("finalizeSolitaireRace__FP13RaceSolitaire");
void slot_updateTimeTrialRecordView__FPv() __asm__("updateTimeTrialRecordView__FPv");
void slot_renderSolitaireOverlay__FPvP7Surface() __asm__("renderSolitaireOverlay__FPvP7Surface");
void slot_finishSolitaireGhostView__FPv() __asm__("finishSolitaireGhostView__FPv");
void slot_allocateGhostView__21SolitaireConstruction() __asm__("allocateGhostView__21SolitaireConstruction");
void slot_saveSolitaireGhostReplay__FUiUi() __asm__("saveSolitaireGhostReplay__FUiUi");
void slot_dispatchReplayView__FP16BattleReplayHostiPv() __asm__("dispatchReplayView__FP16BattleReplayHostiPv");
void slot___tf15RaceMachineTest() __asm__("__tf15RaceMachineTest");
void slot_destroyMachineTestMode__FPvi() __asm__("destroyMachineTestMode__FPvi");
void slot_setupMachineTest__FPvi() __asm__("setupMachineTest__FPvi");
void slot_className__15RaceMachineTest() __asm__("className__15RaceMachineTest");
void slot_handleMachineTestPause__FP10PausedMode() __asm__("handleMachineTestPause__FP10PausedMode");
void slot_finalizeMachineTestRace__FP15RaceMachineTest() __asm__("finalizeMachineTestRace__FP15RaceMachineTest");
void slot_updateMachineTestRecordView__FPv() __asm__("updateMachineTestRecordView__FPv");
void slot___tf11RaceFreeRun() __asm__("__tf11RaceFreeRun");
void slot_destroyFreeRunMode__FPvi() __asm__("destroyFreeRunMode__FPvi");
void slot_setupFreeRun__FPvi() __asm__("setupFreeRun__FPvi");
void slot_commitFreeRunReplay__FPvT0() __asm__("commitFreeRunReplay__FPvT0");
void slot_className__11RaceFreeRun() __asm__("className__11RaceFreeRun");
void slot_handleFreeRunPause__FP10PausedMode() __asm__("handleFreeRunPause__FP10PausedMode");
void slot_finishFreeRunReplay__FPv() __asm__("finishFreeRunReplay__FPv");
void slot_saveFreeRunReplay__FP16SolitaireSessioniPUc() __asm__("saveFreeRunReplay__FP16SolitaireSessioniPUc");
void slot___tf13RaceSolitaire() __asm__("__tf13RaceSolitaire");
void slot_destroySolitaireMode() __asm__("destroySolitaireMode");
void slot_initializeSolitaire__FPvi() __asm__("initializeSolitaire__FPvi");
void slot_className__13RaceSolitaire() __asm__("className__13RaceSolitaire");
void slot___tf12LicensePause() __asm__("__tf12LicensePause");
void slot___tf11RaceLicense() __asm__("__tf11RaceLicense");
void slot_destroyRaceLicense() __asm__("destroy__16RaceLicenseStatei");
void slot_setupRaceLicensePause() __asm__("setupPause__20RaceLicensePauseViewi");
void slot_raceLicenseClassName() __asm__("raceLicenseClassName__FP19RaceLicenseNameView");
void slot_postRaceLicenseFinishEvent() __asm__("postRaceLicenseFinishEvent__FP20RaceLicenseEventView");
void slot___tf14RaceArcadeDemo() __asm__("__tf14RaceArcadeDemo");
void slot_race_arcade_demo_dtor__FPvi() __asm__("race_arcade_demo_dtor__FPvi");
void slot_race_arcade_demo_init__FPvi() __asm__("race_arcade_demo_init__FPvi");
void slot_className__14RaceArcadeDemo() __asm__("className__14RaceArcadeDemo");
void slot_race_arcade_demo_tick__FPv() __asm__("race_arcade_demo_tick__FPv");
void slot_race_arcade_demo_update__FPvf() __asm__("race_arcade_demo_update__FPvf");
void slot_arcadeDemoQuery40__FPC14RaceArcadeDemo() __asm__("arcadeDemoQuery40__FPC14RaceArcadeDemo");
void slot___tf14RaceLinkBattle() __asm__("__tf14RaceLinkBattle");
void slot_destroyLinkBattleMode__FPvi() __asm__("destroyLinkBattleMode__FPvi");
void slot_linkBattleQuery5__FPC14RaceLinkBattle() __asm__("linkBattleQuery5__FPC14RaceLinkBattle");
void slot_initialize__15LinkRaceSession() __asm__("initialize__15LinkRaceSession");
void slot_className__14RaceLinkBattle() __asm__("className__14RaceLinkBattle");
void slot_linkBattleSessionFlag__FUi() __asm__("linkBattleSessionFlag__FUi");
void slot_findLinkEntry__FP13LinkEntryBanki() __asm__("findLinkEntry__FP13LinkEntryBanki");
void slot_pollLinkBattle__FP17LinkBattleSession() __asm__("pollLinkBattle__FP17LinkBattleSession");
void slot_update__15LinkRaceSessionf() __asm__("update__15LinkRaceSessionf");
void slot_linkBattleModeNoop() __asm__("linkBattleModeNoop");
void slot_shutdownLinkBattle__FPv() __asm__("shutdownLinkBattle__FPv");
void slot_finalizeLinkBattle__FPv() __asm__("finalizeLinkBattle__FPv");
void slot_updateLinkBattleOverlay__FPv() __asm__("updateLinkBattleOverlay__FPv");
void slot_processLinkBattleCourse__FPvT0() __asm__("processLinkBattleCourse__FPvT0");
void slot___tf15RaceSplitBattle() __asm__("__tf15RaceSplitBattle");
void slot_destroySplitBattleMode__FPvi() __asm__("destroySplitBattleMode__FPvi");
void slot_draw__11SplitBattleP7Surface() __asm__("draw__11SplitBattleP7Surface");
void slot_setupSplitBattle__FPvi() __asm__("setupSplitBattle__FPvi");
void slot_saveBattleReplay__FP16BattleReplayHostP16BattleReplayFile() __asm__("saveBattleReplay__FP16BattleReplayHostP16BattleReplayFile");
void slot_loadBattleReplay__FP16BattleReplayHostP16BattleReplayFile() __asm__("loadBattleReplay__FP16BattleReplayHostP16BattleReplayFile");
void slot_resetBattleReplay__FP16BattleReplayHost() __asm__("resetBattleReplay__FP16BattleReplayHost");
void slot_className__15RaceSplitBattle() __asm__("className__15RaceSplitBattle");
void slot_splitBattleModeSlotPtr__FUi() __asm__("splitBattleModeSlotPtr__FUi");
void slot_splitBattleEntrySlot__FPvi() __asm__("splitBattleEntrySlot__FPvi");
void slot_updateSplitBattle__FP9SplitRacef() __asm__("updateSplitBattle__FP9SplitRacef");
void slot_handleSplitBattlePause__FPv() __asm__("handleSplitBattlePause__FPv");
void slot_initSplitBattleBase__FPv() __asm__("initSplitBattleBase__FPv");
void slot_updateSplitBattleOverlay__FPv() __asm__("updateSplitBattleOverlay__FPv");
void slot_drawSplitBattleActiveDisplay__FUiUlUl() __asm__("drawSplitBattleActiveDisplay__FUiUlUl");
void slot_processSplitBattleCourse__FP15RaceSplitBattlePv() __asm__("processSplitBattleCourse__FP15RaceSplitBattlePv");
void slot___tft11RaceBattleT1i8() __asm__("__tft11RaceBattleT1i8");
void slot_destroyLinkBattleBase__FP13DisplayHeaderi() __asm__("destroyLinkBattleBase__FP13DisplayHeaderi");
void slot___tft11RaceBattleT1i2() __asm__("__tft11RaceBattleT1i2");
void slot_destroySplitBattleBase__FP13DisplayHeaderi() __asm__("destroySplitBattleBase__FP13DisplayHeaderi");
void slot_destroyLicensePause() __asm__("destroy__16LicensePauseViewi");
void slot_reset__18RacePauseWithRetry() __asm__("reset__18RacePauseWithRetry");
void slot_update__18RacePauseWithRetryP7ControlP16RaceOrganization() __asm__("update__18RacePauseWithRetryP7ControlP16RaceOrganization");
void slot_draw__18RacePauseWithRetryP7Surface() __asm__("draw__18RacePauseWithRetryP7Surface");

// Routines that each release holds under its own name.
#if GT3_RACE_RETRY_PARAMETER
void slot_runRace() __asm__("runRaceWithRetry__FPvii");
void slot_saveSingleReplay() __asm__("saveSinglePlayerReplay__FUiUi");
#else
void slot_runRace() __asm__("runDemoRace__FPvi");
void slot_saveSingleReplay() __asm__("saveSinglePlayerReplayJp__FUiUi");
#endif
#if GT3_REPLAY_FULL_CAR_SETTINGS
void slot_keepRaceRecord() __asm__("keepReplayDriver");
void slot_keepFreeRunReplay() __asm__("snapshotFreeRunReplay__FP13FreeRunReplay");
#else
void slot_keepRaceRecord() __asm__("keepSolitaireRecord__FP21SolitaireSessionState");
void slot_keepFreeRunReplay() __asm__("keepSolitaireFrames__FP21SolitaireSessionState");
#endif
#if GT3_CAR_FRAME_SCENE_PASS
void slot_processCarFrames__15RaceScenePassesf() __asm__("processCarFrames__15RaceScenePassesf");
#define CAR_FRAME_AND_FLARES_SLOTS VIRTUAL_SLOT(processCarFrames__15RaceScenePassesf), VIRTUAL_SLOT(drawCourseFlares__15RaceScenePasses)
#else
#define CAR_FRAME_AND_FLARES_SLOTS VIRTUAL_SLOT(drawCourseFlares__15RaceScenePasses)
#endif

#define RACE_SINGLE_PLAYER_DISPATCH_SLOTS(tfSlot, dtorSlot, initSlot, classNameSlot, setupEntriesSlot) \
    VIRTUAL_SLOT(tfSlot), \
    VIRTUAL_SLOT(dtorSlot), \
    VIRTUAL_SLOT(update__8RaceBase), \
    VIRTUAL_SLOT(drawRacePs2BaseFrame__FPvi), \
    VIRTUAL_SLOT(prepareRacePs2BaseCourseFrame__FPv), \
    VIRTUAL_SLOT(menuMemory__8RaceBase), \
    VIRTUAL_SLOT(raceBaseDefaultQuery), \
    VIRTUAL_SLOT(cameras__8RaceBase), \
    VIRTUAL_SLOT(fillReplayHeader__12RecordedRaceP12ReplayHeader), \
    VIRTUAL_SLOT(initSlot), \
    VIRTUAL_SLOT(prepareGhosts__8RaceBase), \
    VIRTUAL_SLOT(replaySize__8RaceBase), \
    VIRTUAL_SLOT(saveRaceBaseReplay__FPvT0), \
    VIRTUAL_SLOT(fillRaceReplaySummary), \
    VIRTUAL_SLOT(saveSingleReplay), \
    VIRTUAL_SLOT(loadSinglePlayerReplay__FPvPUc), \
    VIRTUAL_SLOT(resetSinglePlayerReplay__FPv), \
    VIRTUAL_SLOT(ghostSize__8RaceBase), \
    VIRTUAL_SLOT(saveRaceBaseGhostReplay__FPvT0), \
    VIRTUAL_SLOT(fillTrialReplaySummary), \
    VIRTUAL_SLOT(loadGhostCar__8RaceBasePv), \
    VIRTUAL_SLOT(loadGhostInput__8RaceBasePv), \
    VIRTUAL_SLOT(saveGhostInput__8RaceBasePv), \
    VIRTUAL_SLOT(raceBaseQuery22__FPC8RaceBase), \
    VIRTUAL_SLOT(keepRecord__8RaceBase), \
    VIRTUAL_SLOT(classNameSlot), \
    VIRTUAL_SLOT(settings__17SinglePlayerState), \
    VIRTUAL_SLOT(singlePlayerModeSlotOrInput__FUiUl), \
    VIRTUAL_SLOT(pollRaceScene__FPc), \
    VIRTUAL_SLOT(race_single_player_update__FPvf), \
    VIRTUAL_SLOT(updateRacePs2BaseFrame__FPv), \
    VIRTUAL_SLOT(race_basic_handle_pause__FPv), \
    VIRTUAL_SLOT(racePs2BaseUpdateNoop), \
    VIRTUAL_SLOT(postRaceFinishEvents__FPv), \
    VIRTUAL_SLOT(requestRacePs2BaseStop__FPv), \
    VIRTUAL_SLOT(stop__8RaceBasei), \
    VIRTUAL_SLOT(race_basic_finalize__FPv), \
    VIRTUAL_SLOT(startRacePs2BaseSound__FPv), \
    VIRTUAL_SLOT(pauseRacePs2BaseSound__FPv), \
    VIRTUAL_SLOT(waitRaceFrame__FPv), \
    VIRTUAL_SLOT(fitTires__8RaceBase), \
    VIRTUAL_SLOT(racePlayerEntryLeafFlag__FUi), \
    VIRTUAL_SLOT(runRace), \
    VIRTUAL_SLOT(restartRacePs2BaseIfRequested__FPv), \
    VIRTUAL_SLOT(setupEntriesSlot), \
    VIRTUAL_SLOT(drawScene__12RaceViewportP7Surface), \
    VIRTUAL_SLOT(race_basic_render_overlay__FPvi), \
    VIRTUAL_SLOT(processBasicRaceCourse__FP9RaceBasicPv), \
    VIRTUAL_SLOT(drawViewport__12RaceViewportP7Surfaceif), \
    VIRTUAL_SLOT(drawRaceScene__FP13RaceSceneView), \
    VIRTUAL_SLOT(drawShadows__15RaceScenePassesP7Surfacei), \
    VIRTUAL_SLOT(drawCars__15RaceScenePassesP7Surfaceiif), \
    VIRTUAL_SLOT(drawReflections__15RaceScenePassesP7Surface), \
    VIRTUAL_SLOT(drawCarMeters__15RaceScenePasses), \
    VIRTUAL_SLOT(drawMirror__10RaceMirrorP7Surfacei), \
    CAR_FRAME_AND_FLARES_SLOTS
}

#endif
