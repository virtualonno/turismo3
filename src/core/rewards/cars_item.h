#ifndef GT3_CORE_REWARDS_CARS_ITEM_H
#define GT3_CORE_REWARDS_CARS_ITEM_H

#if defined(__GNUG__) && defined(CAR_GET_ITEMS_OWNER)
#pragma interface
#endif

#include "award_car_model.h"
#include "car_get_menu_camera.h"
#include "core/menu/object.h"
#include "prize_orbit.h"
#include "prize_spinner.h"
#include "the_car.h"

struct TexTable;
extern unsigned int findPageItemResourceTexture(unsigned int resources, unsigned int def);

namespace gt2k_menu {

struct CarGetPage {
    unsigned char control[652];
    unsigned char navigation[3648 - 652];
    AwardCarModel awards[4];
    int count;
    int selection;
    TexTable *texture;
    const float *odds;
    const char *eventName;
    PrizeOrbit orbit;
    unsigned int revealed : 8;
    unsigned int finished : 8;
};

struct CarsItem : Item {
    PrizeSpinner spinner;
    TheCar cars[4];
    CarGetPage *page;
    void *navigation;
    CarGetMenuCamera camera;
    TexTable *texture;
    CarGetPage *owner;
    int frames;
    float brightness, alpha, position;
    int reserved;
    signed char count;
    signed char phase;

    CarsItem(int count, unsigned id, void *data, void *nav, CarGetPage *control,
             TexTable *texture, CarGetPage *owner);
#ifdef CAR_GET_ITEMS_OWNER
    static float prizeRingAngleHelper(unsigned int param_0) __asm__("prizeRingAngle__FUi");
    virtual ~CarsItem();
    static Item *createCarsItemHelper(CarGetPage *page, unsigned resources, int, unsigned id)
        __asm__("createCarsItem");
#else
    virtual ~CarsItem();
#endif
    virtual void onUpdate();
    virtual void onDraw();

    void initOrbit();
    int isVisible() const __asm__("isVisible__CQ29gt2k_menu13CarVisibility");
    void drawShadow(signed char index, float alpha, int positioned);
    void drawRoulette();
    void drawPrize();
};

#ifdef CAR_GET_ITEMS_OWNER
inline float CarsItem::prizeRingAngleHelper(unsigned int param_0) {
    return reinterpret_cast<const CarsItem *>(param_0)->alpha;
}

inline CarsItem::~CarsItem() {}

inline Item *CarsItem::createCarsItemHelper(CarGetPage *page, unsigned resources, int, unsigned id) {
    void *nav = page->navigation;
    int count = page->count;
    TexTable *texture = page->texture;
    void *data = reinterpret_cast<void *>(::findPageItemResourceTexture(resources, id));
    CarsItem *item = new CarsItem(count, id, data, nav, page, texture, page);
    item->initOrbit();
    return item;
}
#endif

} // namespace gt2k_menu

#endif
