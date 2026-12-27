#include "core/garage/course_catalog.h"
#include "core/garage/record_data.h"
#include "core/garage/tuning_garage.h"
#include "core/menu/records_menu_arg.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"

TuningGarage *savedGarageSelectedCar(unsigned int status);
int savedGarageHasSuperLicense(unsigned int status);

struct PageGroupEntry {
    const char *name;
    const void *ptr;
    int count;
    PageGroupEntry(const char *n, const void *p, int c) : name(n), ptr(p), count(c) {}
};

namespace gt2k_menu {

int isEventConditionFalse() {
    return 0;
}

int eventConditionAlwaysTrue() {
    return 1;
}

struct EventConditions {
    int courseAvailable(const char *key) const;
    int hasFlag27() const;
    int hasFlag28() const;
};

int EventConditions::courseAvailable(const char *key) const {
    int progress = savedGarageHasSuperLicense(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    const CourseCatalog *catalog = reinterpret_cast<const CourseCatalog *>(getCourseDatabase());
    return progress >= catalog->courseValue(key);
}

static inline TuningGarage *eventGarage() {
    unsigned int status = reinterpret_cast<unsigned int>(gt2k_game::getGameStatus());
    return savedGarageSelectedCar(status);
}

int EventConditions::hasFlag27() const {
    TuningGarage *garage = eventGarage();
    if (!garage)
        return 0;
    return garage->ownedParts.test(27);
}

int EventConditions::hasFlag28() const {
    TuningGarage *garage = eventGarage();
    if (!garage)
        return 0;
    return garage->ownedParts.test(28);
}

} // namespace gt2k_menu

extern "C" {
int courseAvailable__CQ29gt2k_menu15EventConditionsPCc(const void *conditions, const char *course);
int hasFlag27__CQ29gt2k_menu15EventConditions(const void *conditions);
int hasFlag28__CQ29gt2k_menu15EventConditions(const void *conditions);
}

namespace gt2k_menu {

static const void *const eventCourseChecks[25] = {
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)courseAvailable__CQ29gt2k_menu15EventConditionsPCc,
    (void *)isEventConditionFalse,
};
static const void *const specialEventChecks[8] = {
    (void *)eventConditionAlwaysTrue,
    (void *)hasFlag27__CQ29gt2k_menu15EventConditions,
    (void *)hasFlag28__CQ29gt2k_menu15EventConditions,
    (void *)eventConditionAlwaysTrue,
    (void *)eventConditionAlwaysTrue,
    (void *)eventConditionAlwaysTrue,
    (void *)eventConditionAlwaysTrue,
    (void *)isEventConditionFalse,
};

PageGroupEntry gtmodePageBindings[2] = {
    PageGroupEntry("r/pro/pro", eventCourseChecks, 25),
    PageGroupEntry("ts/ts_ot", specialEventChecks, 8),
};

extern const int gtmodePageBindingCount = 2;

} // namespace gt2k_menu
