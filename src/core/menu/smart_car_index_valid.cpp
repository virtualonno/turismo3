#include "core/garage/grouped_records.h"
#include "core/garage/record_data.h"
#include "core/menu/arcade_control.h"
#include "gt3/edition.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#if GT3_REGION_HIDDEN_CARS
#include "core/garage/reguration_result.h"
#endif
#include "core/menu/smart_skip_index.h"

namespace gt2k_game {
void *getGameStatus();
}

extern "C" {
int playerClassName__CQ29gt2k_menu13ArcadeControli(const void *ctrl, int player);
int wideField10__C14GroupedRecordsii(const void *db, int index, int count);
const char *wideKey__C14GroupedRecordsii(const void *db, int index, int count);
int available__C13StatusChoicesi(const void *status, int carId);
void *getGameStatus__9gt2k_gamev();
int carDatabaseKey(const char *label);
int isCarHiddenByRegion__9gt2k_menui(int carIndex);
}

namespace gt2k_menu {

bool SmartSkipIndex::move(int delta) {
    int prev = m_value;
    for (;;) {
        bool moved = SmartIndexT<int>::move(delta);
        int valid = isValid(m_value);
        if (!moved) {
            if (!valid) {
                setValue(prev);
            }
            if (prev != m_value) {
                return true;
            }
            return false;
        }
        if (valid) {
            return true;
        }
    }
}

int SmartSkipIndex::getRange() const {
    int count = 0;
    for (int i = m_min; i < m_max; i++) {
        if (isValid(i)) {
            count++;
        }
    }
    return count;
}

int SmartSkipIndex::getValue() const {
    int count = 0;
    for (int i = 0; i < m_value; i++) {
        if (isValid(i)) {
            count++;
        }
    }
    return count;
}

// With a class selected, Japan checks availability alone. The export menus
// also exclude cars hidden in the current region.
int SmartCarIndex::isValid(int index) const {
    int cat = m_secondPlayer ? 2 : 1;
    if (playerClassName__CQ29gt2k_menu13ArcadeControli(m_context, cat) == 0) {
        return 1;
    }
#if !GT3_REGION_HIDDEN_CARS
    void *db = getCourseDatabase();
    int carId = wideField10__C14GroupedRecordsii(
        db,
        index,
        playerClassName__CQ29gt2k_menu13ArcadeControli(m_context, cat));
    return available__C13StatusChoicesi(getGameStatus__9gt2k_gamev(), carId);
#else
    int res = 0;
    int c = playerClassName__CQ29gt2k_menu13ArcadeControli(m_context, cat);
    int carId = wideField10__C14GroupedRecordsii(getCourseDatabase(), index, c);
    const char *label = wideKey__C14GroupedRecordsii(getCourseDatabase(), index, c);
    if (available__C13StatusChoicesi(getGameStatus__9gt2k_gamev(), carId) != 0) {
        if (isCarHiddenByRegion__9gt2k_menui(carDatabaseKey(label)) == 0) {
            res = 1;
        }
    }
    return res;
#endif
}

int SmartCourseIndex::isValid(int index) const {
    CourseDatabase *db = getCourseDatabase();
    ArcadeControl *control = static_cast<ArcadeControl *>(m_context);
    int required = reinterpret_cast<const GroupedRecords *>(db)->compactField6(index, reinterpret_cast<int>(control->modeName()));
    return *reinterpret_cast<int *>(reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x44) >= required;
}

SmartCarIndex::SmartCarIndex(void *context, bool secondPlayer)
    : SmartSkipIndex(context), m_secondPlayer(secondPlayer) {}

} // namespace gt2k_menu
