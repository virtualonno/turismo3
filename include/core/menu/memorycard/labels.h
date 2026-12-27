#ifndef GT3_CORE_MENU_MEMORYCARD_LABELS_H
#define GT3_CORE_MENU_MEMORYCARD_LABELS_H

#include "gt3/edition.h"

// The Japanese release prints fixed text; the others look it up by language.
#if !GT3_LOCALIZED_TEXT
#define CARD_FREE_LABEL "KB Free"
#define CARD_UNFORMATTED_LABEL "Unformatted"
#define FILE_READING_LABEL "reading..."
#define FILE_BROKEN_LABEL "broken"
#define COPY_PROTECT_YES_LABEL "yes"
#define COPY_PROTECT_NO_LABEL "no"
#else
extern const char *MemoryCardTranslations[];
#define CARD_FREE_LABEL MemoryCardTranslations[6]
#define CARD_UNFORMATTED_LABEL MemoryCardTranslations[1]
#define FILE_READING_LABEL MemoryCardTranslations[2]
#define FILE_BROKEN_LABEL MemoryCardTranslations[3]
#define COPY_PROTECT_YES_LABEL MemoryCardTranslations[4]
#define COPY_PROTECT_NO_LABEL MemoryCardTranslations[5]
#define DAMAGED_FILE_LABEL MemoryCardTranslations[9]
#endif

#endif
