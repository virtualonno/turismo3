#ifndef GT3_EDITION_BINDINGS_H
#define GT3_EDITION_BINDINGS_H

/* Release-bound extern "C" declarations for retail symbols whose names differ by build. */

#ifdef __cplusplus
extern "C" {
#if defined(VERSION_JP)
unsigned *clearRaceTimingValue(unsigned *) __asm__("clearDisplayEventMaskJp");
int lookupPresetCarId(unsigned int database, unsigned int index) __asm__("racePresetCarId__FUiUi");
void slot_solitaireMenuMemory() __asm__("solitaireMenuMemoryJp__FUi");
unsigned long queryEntryLanguage(const void *) __asm__("usesBritishLanguage__Fv");
#elif defined(VERSION_EU)
unsigned *clearRaceTimingValue(unsigned *) __asm__("clearDisplayEventMaskEu");
int lookupPresetCarId(unsigned int database, unsigned int index) __asm__("racePresetCarIdEu__FUiUi");
void slot_solitaireMenuMemory() __asm__("solitaireMenuMemoryEu__FUi");
unsigned long queryEntryLanguage(const void *) __asm__("usesBritishLanguageEu__FPCv");
#else
unsigned *clearRaceTimingValue(unsigned *) __asm__("clearDisplayEventMaskUs");
int lookupPresetCarId(unsigned int database, unsigned int index) __asm__("racePresetCarId__FUiUi");
void slot_solitaireMenuMemory() __asm__("solitaireMenuMemoryUs__FUi");
unsigned long queryEntryLanguage(const void *) __asm__("usesBritishLanguage__Fv");
#endif
}
#endif

#endif /* GT3_EDITION_BINDINGS_H */
