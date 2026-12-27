#include "core/system/language_info.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

LanguageInfo::LanguageInfo() {
    lang = GT3_DEFAULT_LANGUAGE_ID;
}

LanguageInfo::~LanguageInfo() {
}

LanguageInfo languageInfo;

const char *LanguageInfo::getCode() {
    switch (lang) {
    case 0: return "JP";
    case 1: return "US";
    case 2: return "BR";
    case 3: return "FR";
    case 4: return "GR";
    case 5: return "IT";
    case 6: return "SP";
    case 7:
    default:
        break;
    }
    return 0;
}

int LanguageInfo::isEuropean() {
    switch (lang) {
    case 0:
    case 1:
        return 0;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        return 1;
    default:
        return 1;
    }
}

void updateLanguagePaths(int lang);

#if GT3_LOCALIZED_TEXT
void setLanguage(LanguageInfo *info, int lang) {
    info->lang = lang;
    updateLanguagePaths(lang);
}
#endif
