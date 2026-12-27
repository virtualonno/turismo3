#include "core/menu/message_catalog.h"

const char *DatabaseRaceCategoryKeys[14] = {
    "TEXT_CATEGORY_ARCADE", "TEXT_CATEGORY_2P_BATTLE",
    "TEXT_CATEGORY_LIMITED_TIME_TRIAL", "TEXT_CATEGORY_FREE_TIME_TRIAL",
    "TEXT_CATEGORY_GT_CHAMPIONSHIP", "TEXT_CATEGORY_GT_LICENSE_B",
    "TEXT_CATEGORY_GT_LICENSE_A", "TEXT_CATEGORY_GT_LICENSE_IB",
    "TEXT_CATEGORY_GT_LICENSE_IA", "TEXT_CATEGORY_GT_LICENSE_SUPER",
    "TEXT_CATEGORY_GT_LICENSE_RALLY", "TEXT_CATEGORY_GT_MACHINE_TEST_400",
    "TEXT_CATEGORY_GT_MACHINE_TEST_1000", "TEXT_CATEGORY_GT_MACHINE_TEST_MAX"
};
const char *DatabaseRaceCategoryTranslations[14] = {
    "Arcade Race", "2P Battle", "Time Trial ", "Free Run", "Championship",
    "License B-", "License A-", "License IB-", "License IA-", "License S-",
    "License R-", "Test 0-400m", "Test 0-1000m", "Test VMAX"
};

namespace GT2KMSGDATABASERACECATEGORY {

Message::Message() : GT2KRealTimeText("DATABASERACECATEGORY", DatabaseRaceCategoryKeys, DatabaseRaceCategoryTranslations, 14) {
}

Message::~Message() {
}

}

GT2KMSGDATABASERACECATEGORY::Message DatabaseRaceCategoryCatalog;
