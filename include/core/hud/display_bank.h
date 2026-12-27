#ifndef GT3_HUD_DISPLAY_BANK_H
#define GT3_HUD_DISPLAY_BANK_H

#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

// RaceSplitDisplay embeds two complete displays before its active index.
enum { raceDisplayBankSize = GT3_RACE_DISPLAY_BANK_SIZE };

#ifdef __cplusplus
extern "C" {
#if GT3_REVISED_HUD_EVENTS
void slot_setNoticeActive() __asm__("raceDisplaySetOptionEnabled__FPvi");
void slot_noticeActive() __asm__("raceDisplayIsOptionEnabled__FUi");
void slot_setOverlayFlagB() __asm__("raceDisplayStoreCurrentCar__FPvi");
void slot_setOverlayFlagA() __asm__("raceDisplayStorePreviewCar__FPvi");
void slot_noticeState() __asm__("raceDisplayReplayObject__FUi");
void slot_setLicenseFlag1() __asm__("setFlag1__18LicenseTestDisplayi");
void slot_setLicenseFlag2() __asm__("setFlag2__18LicenseTestDisplayi");
void slot_setLicenseFlag3() __asm__("setFlag3__18LicenseTestDisplayi");
void slot_setLicenseFlag4() __asm__("setFlag4__18LicenseTestDisplayi");
void setTrialDisplayFlag(void *, int, int) __asm__("setFlag__21TimeTrialDisplayStateii");
#else
void slot_setNoticeActive() __asm__("raceDisplaySetOptionEnabledJp__FUiUi");
void slot_noticeActive() __asm__("raceDisplayIsOptionEnabledJp__FUi");
void slot_setOverlayFlagB() __asm__("raceDisplayStoreCurrentCarJp__FUiUi");
void slot_setOverlayFlagA() __asm__("raceDisplayStorePreviewCarJp__FUiUi");
void slot_noticeState() __asm__("raceDisplayReplayObjectJp__FUi");
void slot_setLicenseFlag1() __asm__("licenseDisplaySetFlag1");
void slot_setLicenseFlag2() __asm__("licenseDisplaySetFlag2");
void slot_setLicenseFlag3() __asm__("licenseDisplaySetFlag3");
void slot_setLicenseFlag4() __asm__("licenseDisplaySetFlag4");
void setTrialDisplayFlag(void *, int, int) __asm__("setSolitaireChannelFlagJp__FUiUiUi");
#endif
}
#endif

#endif
