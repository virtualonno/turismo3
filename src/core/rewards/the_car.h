#ifndef GT3_CORE_REWARDS_THE_CAR_H
#define GT3_CORE_REWARDS_THE_CAR_H

#include "core/garage/car_model_state.h"
#include "core/graphics/menu_tire.h"
#include "car_get_menu_camera.h"

struct CarPreviewColorManager;
CarPreviewColorManager *getCarPreviewManager(void);
void selectCarPreviewCode(void *manager, const char *code);

namespace gt2k_menu {

struct TheCar {
    const char *carCode;
    ModelBlockOwner *block;
    CarModelState model;
    MenuTireModel tires[4];
    float alpha;
    unsigned char visible;

    TheCar() : carCode(0), block(0), alpha(0.0f), visible(0) {}
    virtual ~TheCar() {}

    void selectPreview() const { selectCarPreviewCode(getCarPreviewManager(), carCode); }
    void prepare(const char *code, ModelBlockOwner *source, int variant);
    void setVisible(int value) { visible = value; }
    void step() __asm__("step__Q29gt2k_menu10CarGetFade");
    void applyLighting(const CarGetMenuCamera *camera, float level) __asm__("setCarGetLighting");
    void clearLighting() __asm__("resetCarGetStates__9gt2k_menuv");
    void updateFlags() __asm__("resetCarPreviewModel__9gt2k_menuPc");
    void drawBody() __asm__("draw__17CarGetModelHolder");
    void drawWheels() __asm__("drawWheels__16CarGetWheelState");
};

} // namespace gt2k_menu

#endif
