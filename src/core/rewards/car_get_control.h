#ifndef GT3_CORE_REWARDS_CAR_GET_CONTROL_H
#define GT3_CORE_REWARDS_CAR_GET_CONTROL_H

#include "award_car_model.h"
#include "core/menu/object.h"
#include "core/menu/paged_control_base.h"
#include "core/menu/render_base.h"
#include "core/race/race_entry.h"
#include "prize_orbit.h"

struct TexTable;

extern "C" {
void constructCarEquipments(void *spec);
void destroyCarEquipments(void *spec, int flags);
}

namespace gt2k_menu {

const char *eventTypeName(const signed char &reason);

enum { MAX_AWARD_CARS = 4 };

struct AwardCarSpec : EntryCarSpec {
    AwardCarSpec() { constructCarEquipments(this); }
    ~AwardCarSpec() { destroyCarEquipments(this, 2); }
};

static inline void copyAwardCar(AwardCarModel &to, const AwardCarModel &from) {
    to.code = from.code;
    to.modelId = from.modelId;
    to.block = from.block;
    to.colorIndex = from.colorIndex;
    to.colorId = from.colorId;
}

// The page that spins through the cars an award offers and settles on the one won.
class CarGetControl : public ControlBaseWithPageManager {
    RenderBase m_render;

public:
    AwardCarModel awards[MAX_AWARD_CARS];
    int count;
    int selection;
    TexTable *texture;
    const float *odds;
    const char *eventName;
    PrizeOrbit orbit;
    signed char fieldED4; // starts at -1; no reader is known
    unsigned char revealed;
    unsigned char finished;

    CarGetControl(int cars, const AwardCarModel *models, void *image, const float *weights,
                  const signed char &reason, int initial = -1)
        : count(cars), selection(0), texture(static_cast<TexTable *>(image)), odds(weights),
          eventName(eventTypeName(reason)) {
        fieldED4 = initial;
        orbit.count = cars;
        orbit.spinning = 0;
        revealed = 0;
        finished = 0;
        for (int i = 0; i < cars; ++i) copyAwardCar(awards[i], models[i]);
    }
    void loadPage();
    void unloadPage();
    void init();
    void finish();
    void runPage();
    void execute();
};

} // namespace gt2k_menu

#endif
