#ifndef GT3_CORE_HUD_RACE_NOTICE_EVENTS_DEFERRED_H
#define GT3_CORE_HUD_RACE_NOTICE_EVENTS_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

inline void RaceDisplay::setPrimaryIndex(int value) {
    primaryIndex = value;
}

inline int RaceDisplay::getPrimaryIndex() const {
    return primaryIndex;
}

#if GT3_REVISED_HUD_EVENTS
inline void raceDisplaySetOptionEnabled(RaceDisplay *display, bool value) {
    display->optionEnabled = value;
}

inline bool raceDisplayIsOptionEnabled(unsigned int display) {
    return raceDisplayAt(display)->optionEnabled;
}
#else
inline void raceDisplaySetOptionEnabledJp(RaceDisplay *display, bool value) {
    display->optionEnabled = value;
}

inline bool raceDisplayIsOptionEnabledJp(unsigned int display) {
    return raceDisplayAt(display)->optionEnabled;
}
#endif

static inline void raceDisplaySetFlagMask(RaceDisplay *display, int mask, int enabled) {
    signed char cleared = display->flags & ~mask;
    int result = enabled ? cleared | mask : cleared;
    display->flags = result;
}

inline void RaceDisplay::setFlag0(int enabled) {
    raceDisplaySetFlagMask(this, 0x01, enabled);
}

inline void RaceDisplay::setFlag1(int enabled) {
    raceDisplaySetFlagMask(this, 0x02, enabled);
}

inline void RaceDisplay::setFlag2(int enabled) {
    raceDisplaySetFlagMask(this, 0x04, enabled);
}

inline void RaceDisplay::setFlag3(int enabled) {
    raceDisplaySetFlagMask(this, 0x08, enabled);
}

inline void RaceDisplay::setFlag4(int enabled) {
    raceDisplaySetFlagMask(this, 0x10, enabled);
}

#if GT3_REVISED_HUD_EVENTS
inline int raceDisplayEffectFlags(unsigned int display) {
    return raceDisplayAt(display)->flags;
}

inline void raceDisplayStoreCurrentCar(void *display, int value) {
    static_cast<RaceDisplay *>(display)->currentCar = value;
}

inline void raceDisplayStorePreviewCar(void *display, int value) {
    static_cast<RaceDisplay *>(display)->previewCar = value;
}

inline void RaceDisplay::setDisplayOption(bool value) {
    displayOption = value;
}

inline unsigned long messageDisplayActiveFlag(unsigned int display) {
    return reinterpret_cast<MessageDisplayActiveView *>(display)->active;
}
#else
inline int raceDisplayEffectFlagsJp(unsigned int display) {
    return raceDisplayAt(display)->flags;
}

inline void raceDisplayStoreCurrentCarJp(unsigned int display, unsigned int value) {
    raceDisplayAt(display)->currentCar = value;
}

inline void raceDisplayStorePreviewCarJp(unsigned int display, unsigned int value) {
    raceDisplayAt(display)->previewCar = value;
}

inline void raceDisplayStoreDisplayOptionJp(RaceDisplay *display, bool value) {
    display->displayOption = value;
}

inline bool raceDisplayStoredDisplayOptionJp(unsigned int display) {
    return raceDisplayAt(display)->displayOption;
}
#endif

inline void RaceDisplay::selectModeThree() {
    raceDisplayMode = 3;
}

#if GT3_REVISED_HUD_EVENTS
inline void RaceDisplay::setLastOption(bool value) {
    lastOption = value;
}

inline void RaceDisplay::setDisplayState(int value) {
    displayState = value;
}

inline unsigned long raceDisplayReplayObject(unsigned int param_0) {
    return (int)(param_0 + 0xa3fc);
}
#else
inline void raceDisplayStoreStateJp(unsigned int display, unsigned int value) {
    raceDisplayAt(display)->displayState = value;
}

inline RaceDisplayObjectBase *raceDisplayReplayObjectJp(unsigned int display) {
    return &raceDisplayAt(display)->replay;
}
#endif

inline void RaceDisplay::setSecondaryIndex(int value) {
    secondaryIndex = value;
}

inline void *RaceDisplay::languageResource() {
    return raceDisplayLanguageResource;
}

#endif
