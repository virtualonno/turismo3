#include "core/garage/grouped_records.h"
#include "core/garage/record_data.h"
#include "core/menu/arcade_control.h"
#include "core/menu/records_menu_arg.h"
#include "core/race/show_room_car.h"
#include <string.h>
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"

struct CarEquipmentState;
struct CarPreviewColorManager : ShowRoomCar {
    void setEquipment(const CarEquipmentState *);
};
CarPreviewColorManager *getCarPreviewManager();

namespace gt2k_menu {

struct PowerClass {
    float minimum, maximum;
    char letter, variant;
};

extern const PowerClass arcadePowerClasses[] = {
    { 0.0f, 2.1f, 'S', 0 }, { 2.1f,       3.0f, 'S', 1 },
    { 3.0f, 3.5f, 'A', 0 }, { 3.5f,       5.0f, 'A', 1 },
    { 5.0f, 5.8f, 'B', 0 }, { 5.8f,       6.3f, 'B', 1 },
    { 6.3f, 9.0f, 'C', 0 }, { 9.0f, 1000000.0f, 'C', 1 },
    { 0.0f, 0.0f, '-', 0 }
};

const char *arcadeRaceCodes[][5] = {
    { "AECT0001", "AEBT0001", "AEAT0001", "AEST0001", "AEAD0001" },
    { "ANCT0001", "ANBT0001", "ANAT0001", "ANST0001", "ANAD0001" },
    { "AHCT0001", "AHBT0001", "AHAT0001", "AHST0001", "AHAD0001" },
    { "APCT0001", "APBT0001", "APAT0001", "APST0001", "APAD0001" }
};
extern const int arcadeClassColumns[] = { 0, 1, 2, 3, 4, 0, 0, 0, 0 };

struct ArcadeRaceSession {
    char settings[0x540];
    struct Car {
        char header[16];
        char equipment[488];
    } *player;
};

void formatPowerClassCode(char *out, const char *code) {
    ArcadeRaceSession *session = reinterpret_cast<ArcadeRaceSession *>(
        reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x307c8);
    ArcadeRaceSession::Car *car = session->player;
    getCarPreviewManager()->setEquipment(reinterpret_cast<CarEquipmentState *>(car->equipment));
    int rpm;
    int power = getCarPreviewManager()->peakPower(&rpm, 0x7073, 0);
    int weight = reinterpret_cast<short *>(getCarPreviewManager())[21];
    float ratio = static_cast<float>(weight) / power;
    int i = 0;
    while (arcadePowerClasses[i].letter != '-') {
        if (arcadePowerClasses[i].minimum <= ratio && ratio < arcadePowerClasses[i].maximum)
            break;
        ++i;
    }
    strcpy(out, code);
    out[2] = arcadePowerClasses[i].letter;
    out[7] += arcadePowerClasses[i].variant;
}

static inline GroupedRecords *arcadeRecords() {
    return reinterpret_cast<GroupedRecords *>(getCourseDatabase());
}

const char *ArcadeControl::raceCode() {
    const char *code = 0;
    switch (mode) {
    case 0: {
        int category = firstClass;
        int column = arcadeClassColumns[category];
        const char *custom = 0;
        const char *name = playerClassName(0);
        if (name) custom = reinterpret_cast<const char *>(arcadeRecords()->wideValue(firstCar, reinterpret_cast<int>(name)));
        if (custom && custom[0]) {
            code = custom;
            break;
        }
        if (category == 5 || category == 6) {
            if (isCategoryTwo()) code = arcadeRaceCodes[selectionMode][4];
            else {
                static char adjusted[16];
                formatPowerClassCode(adjusted, arcadeRaceCodes[selectionMode][0]);
                code = adjusted;
            }
        } else code = arcadeRaceCodes[selectionMode][column];
        if (category < 5) {
            GroupedRecords *records = arcadeRecords();
            int car = firstCar;
            int offset = records->wideField12(car, reinterpret_cast<int>(playerClassName(0)));
            if (offset > 0) {
                static char variant[64];
                strcpy(variant, code);
                variant[strlen(variant) - 1] += offset;
                code = variant;
            }
        }
        break;
    }
    case 1:
        code = reinterpret_cast<const char *>(arcadeRecords()->wideValue(firstCar, reinterpret_cast<int>("CLASS_COMPULSORY")));
        break;
    case 2: code = "ATAF0001"; break;
    case 3: code = "A2P0001"; break;
    case 6: code = "ALNK0001"; break;
    case 4: case 5: case 7: break;
    }
    return code;
}

} // namespace gt2k_menu
