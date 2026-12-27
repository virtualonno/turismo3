#ifndef CORE_RACE_RACE_INFORMATION_SLOTS_H
#define CORE_RACE_RACE_INFORMATION_SLOTS_H

#include "core/system/virtual_slot.h"
#include "gt3/edition.h"

// The information classes describe the entries, course and grid of each race mode.
extern "C" {
void slot___tf27RaceSinglePlayerInformation() __asm__("__tf27RaceSinglePlayerInformation");
void slot_destroySinglePlayerInfo__FP14RaceInfoHeaderi() __asm__("destroySinglePlayerInfo__FP14RaceInfoHeaderi");
void slot_getEventId__C15RaceInformation() __asm__("getEventId__C15RaceInformation");
void slot_setRaceSelectionSlot__FUi() __asm__("setRaceSelectionSlot__FUi");
void slot_select__18SinglePlayerCourseUl() __asm__("select__18SinglePlayerCourseUl");
void slot_createSinglePlayerEntries__Fv() __asm__("createSinglePlayerEntries__Fv");
void slot_secondOverride__C15RaceInformation() __asm__("secondOverride__C15RaceInformation");
void slot_raceInfoSetWord48__FUiUi() __asm__("raceInfoSetWord48__FUiUi");
void slot_getEntryLimit__C15RaceInformation() __asm__("getEntryLimit__C15RaceInformation");
void slot_raceInformationQuery9__FPC15RaceInformation() __asm__("raceInformationQuery9__FPC15RaceInformation");
void slot_applySinglePlayerEquipment__FPvT0() __asm__("applySinglePlayerEquipment__FPvT0");
void slot_prepareSinglePlayerGrid__FP13GridSetupInfoP16RaceOrganization() __asm__("prepareSinglePlayerGrid__FP13GridSetupInfoP16RaceOrganization");
void slot_choosePresets__14PresetSelectorP10PresetRacePii() __asm__("choosePresets__14PresetSelectorP10PresetRacePii");
void slot_chooseRange__14PresetSelectorP10PresetRaceii() __asm__("chooseRange__14PresetSelectorP10PresetRaceii");
void slot_identityRaceInformation() __asm__("identityRaceInformation");
void slot___tf24RaceSolitaireInformation() __asm__("__tf24RaceSolitaireInformation");
void slot_destroySolitaireInfo__FP14RaceInfoHeaderi() __asm__("destroySolitaireInfo__FP14RaceInfoHeaderi");
void slot_raceInformationResolvedId__FPv() __asm__("raceInformationResolvedId__FPv");
void slot_setRaceInformationOverrideId__FPvUl() __asm__("setRaceInformationOverrideId__FPvUl");
void slot_createSolitaireEntries__Fv() __asm__("createSolitaireEntries__Fv");
void slot_solitaireInformationQuery8__FPC24RaceSolitaireInformation() __asm__("solitaireInformationQuery8__FPC24RaceSolitaireInformation");
void slot_applySolitaireEquipment__FPvT0() __asm__("applySolitaireEquipment__FPvT0");
void slot_solitaireInitializeGrid() __asm__("solitaireInitializeGrid");
void slot___tf26RaceMachineTestInformation() __asm__("__tf26RaceMachineTestInformation");
void slot_destroyMachineTestInfo__FP14RaceInfoHeaderi() __asm__("destroyMachineTestInfo__FP14RaceInfoHeaderi");
void slot_createMachineTestEntries__Fv() __asm__("createMachineTestEntries__Fv");
void slot_applyMachineTestEquipment__FPvT0() __asm__("applyMachineTestEquipment__FPvT0");
void slot_initializeGrid__C26RaceMachineTestInformationP16RaceOrganization() __asm__("initializeGrid__C26RaceMachineTestInformationP16RaceOrganization");
void slot___tf21RaceGTmodeInformation() __asm__("__tf21RaceGTmodeInformation");
void slot_destroyGTModeInfo__FP14RaceInfoHeaderi() __asm__("destroyGTModeInfo__FP14RaceInfoHeaderi");
void slot_createGTModeEntries__Fv() __asm__("createGTModeEntries__Fv");
void slot_applyGTModeEquipment__FPvT0() __asm__("applyGTModeEquipment__FPvT0");
void slot_prepareGTGrid__FP13GridSetupInfoP16RaceOrganization() __asm__("prepareGTGrid__FP13GridSetupInfoP16RaceOrganization");
void slot___tf25RaceLinkBattleInformation() __asm__("__tf25RaceLinkBattleInformation");
void slot_destroyLinkBattleInfo__FP14RaceInfoHeaderi() __asm__("destroyLinkBattleInfo__FP14RaceInfoHeaderi");
void slot_linkBattleResolvedEventId__FUi() __asm__("linkBattleResolvedEventId__FUi");
void slot_setLinkBattleCategory__FPvUl() __asm__("setLinkBattleCategory__FPvUl");
void slot_createLinkBattleEntries__Fv() __asm__("createLinkBattleEntries__Fv");
void slot_prepareEntry__14LinkBattleInfoP13LinkGridEntry() __asm__("prepareEntry__14LinkBattleInfoP13LinkGridEntry");
void slot_prepareGrid__14LinkBattleInfoP8LinkRace() __asm__("prepareGrid__14LinkBattleInfoP8LinkRace");
void slot___tf22RaceFreeRunInformation() __asm__("__tf22RaceFreeRunInformation");
void slot_destroyFreeRunInfo__FP14RaceInfoHeaderi() __asm__("destroyFreeRunInfo__FP14RaceInfoHeaderi");
void slot_freeRunEntryLimit__Fv() __asm__("freeRunEntryLimit__Fv");
void slot___tf21RaceReplayInformation() __asm__("__tf21RaceReplayInformation");
void slot_destroyReplayInfo__FP14RaceInfoHeaderi() __asm__("destroyReplayInfo__FP14RaceInfoHeaderi");
void slot_getEventId__C21RaceReplayInformation() __asm__("getEventId__C21RaceReplayInformation");
void slot_getCourseId__C21RaceReplayInformation() __asm__("getCourseId__C21RaceReplayInformation");
void slot_createReplayEntries__Fv() __asm__("createReplayEntries__Fv");
void slot_getEntryLimit__C21RaceReplayInformation() __asm__("getEntryLimit__C21RaceReplayInformation");
void slot_loadReplayCar__FP17ReplayRosterOwnerP14ReplayCarState() __asm__("loadReplayCar__FP17ReplayRosterOwnerP14ReplayCarState");
void slot_initializeGrid__C21RaceReplayInformationP16RaceOrganization() __asm__("initializeGrid__C21RaceReplayInformationP16RaceOrganization");
void slot___tft22RaceBattleInformationT1i2() __asm__("__tft22RaceBattleInformationT1i2");
void slot_destroyTwoPlayerInfo__FP14RaceInfoHeaderi() __asm__("destroyTwoPlayerInfo__FP14RaceInfoHeaderi");
void slot_raceInformationQuery4__FPC15RaceInformation() __asm__("raceInformationQuery4__FPC15RaceInformation");
void slot_raceInformationReservedSlot() __asm__("raceInformationReservedSlot");
void slot_initializeGrid__C15RaceInformationP16RaceOrganization() __asm__("initializeGrid__C15RaceInformationP16RaceOrganization");
void slot___tft22RaceBattleInformationT1i8() __asm__("__tft22RaceBattleInformationT1i8");
void slot_destroyEightPlayerInfo__FP14RaceInfoHeaderi() __asm__("destroyEightPlayerInfo__FP14RaceInfoHeaderi");
void slot___tf27RaceChampionshipInformation() __asm__("__tf27RaceChampionshipInformation");
void slot_destroyChampionshipInfo__FP14RaceInfoHeaderi() __asm__("destroyChampionshipInfo__FP14RaceInfoHeaderi");
void slot_championshipPointsOf__FUiUi() __asm__("championshipPointsOf__FUiUi");
void slot_prepareGrid__20ChampionshipProgressP16RaceOrganization() __asm__("prepareGrid__20ChampionshipProgressP16RaceOrganization");
void slot___tf26RaceSplitBattleInformation() __asm__("__tf26RaceSplitBattleInformation");
void slot_race_battle2_info_dtor__FPvi() __asm__("race_battle2_info_dtor__FPvi");
void slot_createSplitBattleEntries__Fv() __asm__("createSplitBattleEntries__Fv");
void slot_applySplitBattleEquipment__FPvT0() __asm__("applySplitBattleEquipment__FPvT0");
void slot_initializeGrid__C26RaceSplitBattleInformationP16RaceOrganization() __asm__("initializeGrid__C26RaceSplitBattleInformationP16RaceOrganization");

// Routines that each release holds under its own name.
#if GT3_REVISED_HUD_EVENTS
void slot_informationLastQuery() __asm__("raceInformationLastQuery__FUi");
#else
void slot_informationLastQuery() __asm__("raceInformationLastQueryJp__FUi");
#endif
}

#endif
