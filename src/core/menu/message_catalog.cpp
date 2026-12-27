#include "core/menu/message_catalog.h"
#include "gt3/edition.h"
#include "core/system/database_io.h"
#include <string.h>

RealTimeTextHeader *g_realTimeText = 0;

// The American and European releases choose among languages: a change of
// language replaces every catalog's translations. The Japanese one has a
// single language and only loads the file.
#if GT3_LOCALIZED_TEXT
extern int languageInfo;
extern GT2KRealTimeText *messageCatalogs;

RealTimeTextEntry *findRealTimeTextEntry(const char *key) {
    int lo = 0;
    int hi = g_realTimeText->entryCount;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        int cmp = strcmp(key, g_realTimeText->entries[mid].key);
        if (cmp == 0) {
            return &g_realTimeText->entries[mid];
        }
        if (cmp < 0) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    return 0;
}

void updateLanguagePaths(int lang);
#endif

static inline void relocatePointer(const char *&ptr, void *base) {
    ptr = reinterpret_cast<const char *>(reinterpret_cast<unsigned int>(ptr) + reinterpret_cast<unsigned int>(base));
}

void loadRealtimeText() {
#if GT3_LOCALIZED_TEXT
    if (g_realTimeText != 0) {
        return;
    }
#endif
    RealTimeTextHeader *hdr = reinterpret_cast<RealTimeTextHeader *>(
        readDatabaseFile("text/realtime.dat", 0, 0, 1, &databaseIoContext));
    g_realTimeText = hdr;
    hdr->textBase += reinterpret_cast<unsigned int>(hdr);
    for (unsigned int i = 0; i < g_realTimeText->entryCount; i++) {
        relocatePointer(g_realTimeText->entries[i].key, hdr);
    }
#if GT3_LOCALIZED_TEXT
    int lang = languageInfo;
    updateLanguagePaths(lang);
#endif
}

#if GT3_LOCALIZED_TEXT
void updateLanguagePaths(int lang) {
    char buf[1024];
    char *langBase = g_realTimeText->textBase + g_realTimeText->languageStride * lang;
    for (GT2KRealTimeText *cat = messageCatalogs; cat != 0; cat = cat->next) {
        for (int i = 0; i < cat->count; ++i) {
            strcpy(buf, cat->name);
            strcat(buf, "_");
            strcat(buf, cat->keys[i]);
            RealTimeTextEntry *entry = findRealTimeTextEntry(buf);
            if (entry && strlen(langBase + entry->offset) != 0) {
                cat->translations[i] = langBase + entry->offset;
            }
        }
    }
}
#endif

GT2KRealTimeText *messageCatalogs = 0;

GT2KRealTimeText::GT2KRealTimeText(const char *name, const char **keys, const char **translations, int count)
    : next(messageCatalogs), name(name), keys(keys), translations(translations), count(count) {
    messageCatalogs = this;
}

GT2KRealTimeText::~GT2KRealTimeText() {
}
