#include <string.h>
#include "gt3/compiler.h"
#include "core/garage/award_list.h"
#include "core/garage/award_race.h"
#include "core/garage/award_result.h"
#include "core/garage/course_catalog.h"
#include "core/garage/course_flags.h"
#include "core/garage/course_ranks.h"
#include "core/garage/license_records.h"
#include "core/garage/race_category.h"
#include "core/garage/record_data.h"
#include "core/system/pdistd_print_format.h"
#include "core/garage/reguration_result.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"

struct TuningGarage;
struct TrialRecordBlock;
float getGarageCompletionRatio(TuningGarage *garage);
bool allTrialsCleared(const TrialRecordBlock *records);
int sameAwardStem(const char *first, const char *second);
int classifyGarageEvent(const char *name);
int garageNamesMatch(const char *a, const char *b);
void classifyAwardKey(const char *key, unsigned char *outKind, int *outGroup);
bool allArcadeEasyCompleted(unsigned int events);
bool allArcadeNormalCompleted(unsigned int events);
bool allArcadeHardCompleted(unsigned int events);
bool allArcadeProCompleted(unsigned int events);
int courseCatalogGroupCount(unsigned int catalog);
const char *courseCatalogGroupName(unsigned int catalog, unsigned int index);

// How a championship code is classified: easy, normal and hard are 1 to 3.
struct GarageEvent {
    int kind;

    GarageEvent(const char *code) : kind(classifyGarageEvent(code)) {}
    int difficulty() const { return kind; }
};

namespace gt2k_game {

struct GameStatus;
GameStatus *getGameStatus();

} // namespace gt2k_game

static inline CourseRanks *courseRanks() {
    return (CourseRanks *)((char *)gt2k_game::getGameStatus() + 0x23510);
}

static inline LicenseRecords *licenseRecords() {
    return (LicenseRecords *)((char *)gt2k_game::getGameStatus() + 0x1f550);
}

const char *awardReasonName(signed char reason) {
    switch (reason) {
    case -1:
        return "UNKNOWN_REASON";
    case 0:
        return "SOLO_RACE_CLEAR";
    case 1:
        return "CHAMPIONSHIP_WIN";
    case 2:
        return "ENDURO_WIN";
    case 3:
        return "LICENSE_B_ALL_GOLD";
    case 4:
        return "LICENSE_A_ALL_GOLD";
    case 5:
        return "LICENSE_IB_ALL_GOLD";
    case 6:
        return "LICENSE_IA_ALL_GOLD";
    case 7:
        return "LICENSE_S_ALL_GOLD";
    case 8:
        return "LICENSE_D_ALL_GOLD";
    case 9:
        return "ARCADE_EASY_COMPLETE";
    case 10:
        return "ARCADE_NORMAL_COMPLETE";
    case 11:
        return "ARCADE_HARD_COMPLETE";
    case 12:
        return "ARCADE_PRO_COMPLETE";
    case 13:
        return "GTMODE_BEGINNER_COMPLETE";
    case 14:
        return "GTMODE_AMA_COMPLETE";
    case 15:
        return "GTMODE_PRO_COMPLETE";
    case 16:
        return "GTMODE_DIRT_COMPLETE";
    case 17:
        return "GTMODE_ENDURO_COMPLETE";
    case 18:
        return "ACHIEVE_50";
    case 19:
        return "ACHIEVE_75";
    case 20:
        return "ACHIEVE_100";
    case 21:
        return "GTMODE_COMPLETE";
    case 22:
        return "ARCADE_COMPULSOLY_COMPLETE";
    default:
        return "???";
    }
}

ee_u64 isValidAwardReason(ee_u64 param_0) {
    return (param_0 & 255) < 23;
}

namespace ee {
extern "C" int strlen(const char *);
}

int classifyGarageEvent(const char *name) {
    if (!name) return 0;
    if (ee::strlen(name) > 0) {
        if (name[0] == 'G') {
            if (strstr(name, "_e_")) return 1;
            if (strstr(name, "_n_")) return 2;
            if (strstr(name, "_h_")) return 3;
        } else if (name[0] == 'E') return 5;
        else if (name[0] == 'D') return 4;
    }
    return 0;
}

void classifyAwardKey(const char *key, unsigned char *outKind, int *outGroup) {
    int len = strlen(key);
    if (len >= 5 && key[len - 4] == '0' && key[len - 3] == '0' &&
        key[len - 2] == '0' && key[len - 1] == '0') {
        if (key[0] == 'L') {
            if (garageNamesMatch(key, "L0B0000")) {
                *outKind = 3;
            } else if (garageNamesMatch(key, "L0A0000")) {
                *outKind = 4;
            } else if (garageNamesMatch(key, "LIB0000")) {
                *outKind = 5;
            } else if (garageNamesMatch(key, "LIA0000")) {
                *outKind = 6;
            } else if (garageNamesMatch(key, "L0S0000")) {
                *outKind = 7;
            } else if (garageNamesMatch(key, "L0R0000")) {
                *outKind = 8;
            }
        } else {
            *outKind = 0;
        }
        *outGroup = 0;
        return;
    }
    if (len >= 5 &&
        key[len - 4] >= '0' && key[len - 4] <= '9' &&
        key[len - 3] >= '0' && key[len - 3] <= '9' &&
        key[len - 2] == '0' && key[len - 1] == '0') {
        *outKind = 1;
        *outGroup = 0;
        return;
    }
    if (len >= 5 &&
        key[len - 4] == '0' && key[len - 3] == '0' &&
        key[len - 2] == '0' &&
        key[len - 1] >= '1' && key[len - 1] <= '9') {
        *outKind = 2;
        *outGroup = 0;
        return;
    }
    if (garageNamesMatch(key, "arcade_compulsory_complete")) {
        *outKind = 22;
        *outGroup = 0;
    } else if (garageNamesMatch(key, "arcade_easy_complete")) {
        *outKind = 9;
        *outGroup = 1;
    } else if (garageNamesMatch(key, "arcade_normal_complete")) {
        *outKind = 10;
        *outGroup = 1;
    } else if (garageNamesMatch(key, "arcade_hard_complete")) {
        *outKind = 11;
        *outGroup = 1;
    } else if (garageNamesMatch(key, "arcade_pro_complete")) {
        *outKind = 12;
        *outGroup = 1;
    } else if (garageNamesMatch(key, "gtmode_beginner_complete")) {
        *outKind = 13;
        *outGroup = 1;
    } else if (garageNamesMatch(key, "gtmode_amateur_complete")) {
        *outKind = 14;
        *outGroup = 1;
    } else if (garageNamesMatch(key, "gtmode_pro_complete")) {
        *outKind = 15;
        *outGroup = 1;
    } else if (garageNamesMatch(key, "gtmode_dirt_complete")) {
        *outKind = 16;
        *outGroup = 1;
    } else if (garageNamesMatch(key, "gtmode_enduro_complete")) {
        *outKind = 17;
        *outGroup = 1;
    } else if (garageNamesMatch(key, "gtmode_complete")) {
        *outKind = 21;
        *outGroup = 2;
    } else if (garageNamesMatch(key, "achieve_half")) {
        *outKind = 18;
        *outGroup = 3;
    } else if (garageNamesMatch(key, "achieve_3_quoter")) {
        *outKind = 19;
        *outGroup = 4;
    } else if (garageNamesMatch(key, "achieve_complete")) {
        *outKind = 20;
        *outGroup = 5;
    }
}

// Award path names include a four-character extension.
int sameAwardStem(const char *first, const char *second) {
    char a[64], b[64];
    int lenA = strlen(first);
    int lenB = strlen(second);
    strcpy(a, first);
    strcpy(b, second);
    a[lenA - 4] = 0;
    b[lenB - 4] = 0;
    return strcmp(a, b) == 0;
}

extern "C" {
// Decides the awards tied to one event: its series, its round, or its license group.
AwardResult checkRaceAward(const char *code, const char *key, signed char reason) {
    RaceCategory type;
    int sub;
    parseRaceCode(code, &type, &sub);
    AwardResult result(reason);
    switch (type) {
    case RACE_CATEGORY_TIME_TRIAL:
        if (reason != 22) return result;
        result.earned = allTrialsCleared(
            (const TrialRecordBlock *)((char *)gt2k_game::getGameStatus() + 0x246f8));
        return result;
    case RACE_CATEGORY_CHAMPIONSHIP:
    case RACE_CATEGORY_CHAMPIONSHIP_D: {
        if (reason != 0) return result;
        if (!sameAwardStem(code, key)) return result;
        // Every round of the series must have been won.
        bool won = true;
        CourseRanks *ranks = courseRanks();
        char series[64];
        int length = strlen(code);
        strcpy(series, code);
        series[length - 2] = 0;
        for (int round = 1; round < 10; ++round) {
            char name[64];
            pdistd::sprintf(name, "%s%02d", series, round);
            AwardRace db;
            if (db.select(carDatabaseKey(name))) {
                if (ranks->rankFor((int)name) != 0) {
                    won = false;
                    break;
                }
            } else {
                break;
            }
        }
        result.earned = won;
        return result;
    }
    case RACE_CATEGORY_CHAMPIONSHIP_ROUND:
        if (reason != 1) return result;
        if (!sameAwardStem(code, key)) return result;
        result.earned = courseRanks()->rankFor((int)code) == 0;
        return result;
    case RACE_CATEGORY_CHAMPIONSHIP_E:
        if (reason != 2) return result;
        if (!sameAwardStem(code, key)) return result;
        result.earned = courseRanks()->rankFor((int)code) == 0;
        return result;
    case RACE_CATEGORY_LICENSE_B:
        if (reason != 3) return result;
        result.earned = licenseRecords()->allGold(0);
        return result;
    case RACE_CATEGORY_LICENSE_A:
        if (reason != 4) return result;
        result.earned = licenseRecords()->allGold(1);
        return result;
    case RACE_CATEGORY_LICENSE_IB:
        if (reason != 5) return result;
        result.earned = licenseRecords()->allGold(2);
        return result;
    case RACE_CATEGORY_LICENSE_IA:
        if (reason != 6) return result;
        result.earned = licenseRecords()->allGold(3);
        return result;
    case RACE_CATEGORY_LICENSE_S:
        if (reason != 7) return result;
        result.earned = licenseRecords()->allGold(4);
        return result;
    case RACE_CATEGORY_LICENSE_R:
        if (reason != 8) return result;
        result.earned = licenseRecords()->allGold(5);
        return result;
    }
    return result;
}

// Decides the awards for finishing every event of one difficulty or series.
AwardResult checkGroupAward(const char *code, signed char reason) {
    RaceCategory type;
    int sub;
    parseRaceCode(code, &type, &sub);
    AwardResult result(reason);
    switch (type) {
    case RACE_CATEGORY_ARCADE:
    case RACE_CATEGORY_TIME_TRIAL:
        if ((int)strlen(code) >= 3) {
            unsigned events = (unsigned)gt2k_game::getGameStatus() + 0x23bb8;
            // The code's second letter is the arcade difficulty.
            switch (code[1]) {
            case 'E':
                if (reason != 9) return result;
                result.earned = allArcadeEasyCompleted(events);
                return result;
            case 'N':
                if (reason != 10) return result;
                result.earned = allArcadeNormalCompleted(events);
                return result;
            case 'H':
                if (reason != 11) return result;
                result.earned = allArcadeHardCompleted(events);
                return result;
            case 'P':
                if (reason != 12) return result;
                result.earned = allArcadeProCompleted(events);
                return result;
            }
        }
        // Other codes are tested as championship E.
    case RACE_CATEGORY_CHAMPIONSHIP_E:
        if (reason != 17) return result;
        result.earned = courseRanks()->checkGroupSeven();
        return result;
    case RACE_CATEGORY_CHAMPIONSHIP_D:
        if (reason != 16) return result;
        result.earned = courseRanks()->checkGroupEight();
        return result;
    case RACE_CATEGORY_CHAMPIONSHIP:
    case RACE_CATEGORY_CHAMPIONSHIP_ROUND: {
        GarageEvent event(code);
        CourseRanks *ranks = courseRanks();
        switch (event.difficulty()) {
        case 1:
            if (reason != 13) return result;
            result.earned = ranks->meetsFirst();
            return result;
        case 2:
            if (reason != 14) return result;
            result.earned = ranks->meetsSecond();
            return result;
        case 3:
            if (reason != 15) return result;
            result.earned = ranks->meetsThird();
            return result;
        }
        return result;
    }
    }
    return result;
}

AwardResult checkAllCoursesAward(const char *code, signed char reason) {
    RaceCategory type;
    int sub;
    parseRaceCode(code, &type, &sub);
    AwardResult result(reason);
    switch (type) {
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
        if (reason != 21) return result;
        result.earned = courseRanks()->allFirst();
        return result;
    }
    return result;
}

AwardResult checkCompletion50(signed char reason) {
    AwardResult result(reason);
    if (reason != 18) return result;
    result.earned = getGarageCompletionRatio((TuningGarage *)gt2k_game::getGameStatus()) >= 0.5f;
    return result;
}

AwardResult checkCompletion75(signed char reason) {
    AwardResult result(reason);
    if (reason != 19) return result;
    result.earned = getGarageCompletionRatio((TuningGarage *)gt2k_game::getGameStatus()) >= 0.75f;
    return result;
}

AwardResult checkCompletion100(signed char reason) {
    AwardResult result(reason);
    if (reason != 20) return result;
    result.earned = getGarageCompletionRatio((TuningGarage *)gt2k_game::getGameStatus()) >= 1.0f;
    return result;
}

// Lists the awards earned by finishing an event in the given place.
AwardList *collectAwards(AwardList *list, const char *code, int place) {
    int i;
    list->count = 0;
    if (code) {
        bool settled[6];
        const char *keys[6];
        signed char reasons[6];
        for (i = 0; i < 6; ++i) {
            settled[i] = false;
            keys[i] = 0;
            reasons[i] = -1;
        }
        CourseFlags *flags = (CourseFlags *)((char *)gt2k_game::getGameStatus() + 0x2ee60);
        int count = courseCatalogGroupCount((unsigned)getCourseDatabase());
        for (int race = 0; race < count; ++race) {
            const char *key = courseCatalogGroupName((unsigned)getCourseDatabase(), race);
            if (!key) continue;
            bool fresh = false;
            if (((CourseCatalog *)getCourseDatabase())->eventCount(key) >= 2) {
                if (code && garageNamesMatch(code, key) && place < 1) fresh = true;
            } else {
                fresh = !flags->marked(key);
            }
            AwardResult result(-1);
            unsigned char reason;
            int group;
            classifyAwardKey(key, &reason, &group);
            if (settled[group] != true) {
                switch (group) {
                case 0: result = checkRaceAward(code, key, reason); break;
                case 1: result = checkGroupAward(code, reason); break;
                case 2: result = checkAllCoursesAward(code, reason); break;
                case 3: result = checkCompletion50(reason); break;
                case 4: result = checkCompletion75(reason); break;
                case 5: result = checkCompletion100(reason); break;
                }
                bool earned = result.earned;
                settled[group] = earned;
            }
            if (fresh && result.earned) {
                keys[group] = key;
                reasons[group] = result.reason;
            }
        }
        list->count = 0;
        for (i = 0; i < 6; ++i) {
            if (keys[i]) {
                list->keys[list->count] = keys[i];
                list->reasons[list->count] = reasons[i];
                ++list->count;
            }
        }
    }
    return list;
}

}

ee_u64 awardListSize(unsigned int param_0) {
    ee_u64 val_1;

    val_1 = (ee_u64)(int)*(unsigned int *)(unsigned char *)(unsigned int)param_0;
    return (ee_u64)val_1;
}

ee_u64 awardListKey(unsigned int param_0, unsigned int param_1) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + (param_1 << 2) + 4);
}

ee_u64 awardListReason(unsigned int param_0, unsigned int param_1) {
    return (signed char)*(unsigned char *)(unsigned char *)(param_0 + param_1 + 28);
}
