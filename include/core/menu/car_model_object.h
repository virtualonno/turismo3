#ifndef GT3_CORE_MENU_CAR_MODEL_OBJECT_H
#define GT3_CORE_MENU_CAR_MODEL_OBJECT_H

#include "core/menu/garage_wheel_model.h"
#include "core/menu/object.h"

struct GarageEntryView;
void setCarBodyColor(void *, int);
const char *carEntrySetting(GarageEntryView *);
namespace gt2k_menu {

struct CarModelObject : Transitive {
    char state[200 - sizeof(Transitive)];
    int mode;
    char setup[528 - 204];
    struct View {
        char state[148];
        float x, y, width, height;
    } view;
    char reserved[4];
    float angle;
    char tail[1824 - 700];

    CarModelObject(int depth, void *preview, int second, int slot);
    void setPreviewKey(const char *);
    virtual void onUpdate();
    virtual void onDraw();
    virtual ~CarModelObject();
};

} // namespace gt2k_menu

#endif
