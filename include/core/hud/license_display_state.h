#ifndef CORE_HUD_LICENSE_DISPLAY_STATE_H
#define CORE_HUD_LICENSE_DISPLAY_STATE_H

#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

struct LicenseRace;

// The race event that carries music cues; later builds add one event before it.
enum { MusicEvent = GT3_RACE_MUSIC_EVENT };

// The byte pair is the display's state and the phase within it.
struct ExaminationStatus {
    enum { State, Phase };
    unsigned char flags[4];
    void *input;
};

// The license display's own fields behind the shared race display.
struct LicenseDisplayState {
    enum {
        NoticeFlagsOffset = GT3_LICENSE_NOTICE_FLAGS_OFFSET,
        StatusOffset = GT3_LICENSE_STATUS_OFFSET
    };
    const void *dispatch;
    int raceLayout, layout, mode;
    int shownCar, selection;
    LicenseRace *race;
    unsigned char instruments[NoticeFlagsOffset - 28];
    signed char noticeFlags;
    unsigned char messages[StatusOffset - NoticeFlagsOffset - 1];
    ExaminationStatus status;
    bool passed : 8;

#if GT3_REVISED_HUD_EVENTS
    void setFlag(int index, int value);
#else
    void setFlag(int index, int value) __asm__("licenseDisplaySetFlagJp__FUiUiUi");
#endif
    int getFlag(int index) const;
    void setInput(void *value);
    int currentPhase() const;
    void advancePhase();
    void setPhase(int phase);
};

#endif
