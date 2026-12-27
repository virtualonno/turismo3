#include "core/hud/display_bank.h"
#include "core/hud/examination_display_common.h"
#include "core/hud/race_messages.h"
#include "core/system/virtual_slot.h"
#include "notice_label.h"
#include "core/hud/notice_display.h"
#include <new>
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"

extern "C" {
void __rtti_si(void *, const char *, void *);
void *raceDisplayTypeInfo() __asm__("__tf11RaceDisplay");
extern int raceDisplayTypeInfoObj[3] __asm__("__ti11RaceDisplay");

void slot___tf18RaceFreeRunDisplay() __asm__("__tf18RaceFreeRunDisplay");
void slot_initialize__11RaceDisplayP9RaceBasicii() __asm__("initialize__11RaceDisplayP9RaceBasicii");
void slot_raceDisplayNoop() __asm__("raceDisplayNoop");
void slot_advanceRaceDisplay() __asm__("advanceRaceDisplay");
void slot_drawBaseOverlay__FP11ModeOverlayPv() __asm__("drawBaseOverlay__FP11ModeOverlayPv");
void slot_setPrimaryIndex__11RaceDisplayi() __asm__("setPrimaryIndex__11RaceDisplayi");
void slot_race_display_set_visible_mode__FPvi() __asm__("race_display_set_visible_mode__FPvi");
void slot_setFlag0__11RaceDisplayi() __asm__("setFlag0__11RaceDisplayi");
void slot_setFlag1__11RaceDisplayi() __asm__("setFlag1__11RaceDisplayi");
void slot_setFlag2__11RaceDisplayi() __asm__("setFlag2__11RaceDisplayi");
void slot_setFlag3__11RaceDisplayi() __asm__("setFlag3__11RaceDisplayi");
void slot_setFlag4__11RaceDisplayi() __asm__("setFlag4__11RaceDisplayi");
void slot_showRaceFinish__FP13NoticeDisplayP10NoticeRaceii() __asm__("showRaceFinish__FP13NoticeDisplayP10NoticeRaceii");
void slot_raceDisplayPrepareRaceNoop() __asm__("raceDisplayPrepareRaceNoop");
void slot_showFreeRunNotices__FP13NoticeDisplay() __asm__("showFreeRunNotices__FP13NoticeDisplay");
void slot_freeRunDisplayFinishNotice() __asm__("freeRunDisplayFinishNotice");
void slot_showNoticeTime__FP13NoticeDisplayi() __asm__("showNoticeTime__FP13NoticeDisplayi");
void slot_destroyFreeRunDisplay__FP13DisplayHeaderi() __asm__("destroyFreeRunDisplay__FP13DisplayHeaderi");
}

extern const VirtualSlot FreeRunDisplayDispatch[] = {
    VIRTUAL_SLOT(__tf18RaceFreeRunDisplay),
    VIRTUAL_SLOT(initialize__11RaceDisplayP9RaceBasicii),
    VIRTUAL_SLOT(raceDisplayNoop),
    VIRTUAL_SLOT(advanceRaceDisplay),
    VIRTUAL_SLOT(drawBaseOverlay__FP11ModeOverlayPv),
    VIRTUAL_SLOT(setNoticeActive),
    VIRTUAL_SLOT(noticeActive),
    VIRTUAL_SLOT(setPrimaryIndex__11RaceDisplayi),
    VIRTUAL_SLOT(setOverlayFlagB),
    VIRTUAL_SLOT(setOverlayFlagA),
    VIRTUAL_SLOT(race_display_set_visible_mode__FPvi),
    VIRTUAL_SLOT(setFlag0__11RaceDisplayi),
    VIRTUAL_SLOT(setFlag1__11RaceDisplayi),
    VIRTUAL_SLOT(setFlag2__11RaceDisplayi),
    VIRTUAL_SLOT(setFlag3__11RaceDisplayi),
    VIRTUAL_SLOT(setFlag4__11RaceDisplayi),
    VIRTUAL_SLOT(noticeState),
    VIRTUAL_SLOT(showRaceFinish__FP13NoticeDisplayP10NoticeRaceii),
    VIRTUAL_SLOT(raceDisplayPrepareRaceNoop),
    VIRTUAL_SLOT(showFreeRunNotices__FP13NoticeDisplay),
    VIRTUAL_SLOT(freeRunDisplayFinishNotice),
    VIRTUAL_SLOT(showNoticeTime__FP13NoticeDisplayi),
    VIRTUAL_SLOT(destroyFreeRunDisplay__FP13DisplayHeaderi),
};

__asm__(".comm __ti18RaceFreeRunDisplay,12,8");

extern int raceFreeRunDisplayTypeInfoObj[3] __asm__("__ti18RaceFreeRunDisplay");

DisplayHeader *constructFreeRunDisplay(DisplayHeader *object) {
    constructRaceDisplay(object);
    object->dispatch = reinterpret_cast<const int *>(FreeRunDisplayDispatch);
    return object;
}

void showFreeRunNotices(NoticeDisplay *panel) {
    prepareFreeRunNotice(panel);
    NoticeLabel *label = panel->notice();
    label->color = 0x802bcc49;
    showNoticeLabel(label, RaceDisplayTranslations[16], 3.0f, 2.0f);
    label->color = 0x802bcc49;
    showNoticeLabel(label, RaceDisplayTranslations[17], 3.0f, 0.0f);
}

extern "C" void freeRunDisplayFinishNotice(void) {
}

void destroyFreeRunDisplay(DisplayHeader *object, int flags) {
    object->dispatch = reinterpret_cast<const int *>(FreeRunDisplayDispatch);
    destroyRaceDisplay(object, flags);
}

extern "C" void *raceFreeRunDisplayTypeInfo() __asm__("__tf18RaceFreeRunDisplay");
extern "C" void *raceFreeRunDisplayTypeInfo() {
    if (!raceFreeRunDisplayTypeInfoObj[0]) {
        raceDisplayTypeInfo();
        __rtti_si(raceFreeRunDisplayTypeInfoObj, "18RaceFreeRunDisplay", raceDisplayTypeInfoObj);
    }
    return raceFreeRunDisplayTypeInfoObj;
}
