#include "core/race/race_units.h"
#include "gt3/edition.h"
#include "core/system/language_info.h"

extern "C" RaceUnits raceUnits;
extern void selectCourseDirectory(int dir);

namespace gt2k_menu {

// Japan has no language selection.
#if GT3_LOCALIZED_TEXT
void selectCourseDirectoryForIndex(int index) {
    switch (index) {
#if GT3_MULTI_LANGUAGE_BOOT
    case -1:
        break;
#endif
    case 0:
        selectCourseDirectory(1);
        break;
    case 1:
        selectCourseDirectory(2);
        break;
    case 2:
        selectCourseDirectory(3);
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        selectCourseDirectory(4);
        break;
    case 7:
        break;
    }
}

void setRaceUnitsRegionForIndex(int index) {
    int region = 0;
    switch (index) {
#if GT3_MULTI_LANGUAGE_BOOT
    case -1:
        break;
#endif
    case 0:
        region = 1;
        break;
    case 1:
        region = 2;
        break;
    case 2:
        region = 3;
        break;
    case 3:
        region = 4;
        break;
    case 4:
        region = 5;
        break;
    case 5:
        region = 6;
        break;
    case 6:
        region = 7;
        break;
    case 7:
        break;
    }
    raceUnits.setRegion(region);
}

void applyLanguageSelection(int lang) {
    setLanguage(&languageInfo, lang);
    selectCourseDirectoryForIndex(lang);
    setRaceUnitsRegionForIndex(lang);
}
#endif

} // namespace gt2k_menu
