#ifndef GT3_CORE_MENU_POINTER_H
#define GT3_CORE_MENU_POINTER_H

#include "core/menu/object.h"

namespace gt2k_menu {

// One step of the script that animates a menu item.
struct MenuColorCommand {
    int op;
    int args[11];
};

extern const MenuColorCommand decideEffectCommands[];

class DecideEffect : public Transitive {
    int *finished;
    const float *zoom;
    const float *centerX;
    const float *centerY;
public:
    DecideEffect(int *done, float x, float y, float w, float h);
    virtual void onDraw();
    virtual void onUpdate();
    virtual void onStartHook() __asm__("finish__Q29gt2k_menu12DecideEffect");
    void bindView(const float *scale, const float *x, const float *y);
    void finish();
};

class Pointer : public Item {
    float targetX;
    float targetY;
    float zoom;
    float centerX;
    float centerY;
    float screenX;
    float screenY;
public:
    Pointer(const void *data, const void *arg);
    void setView(float scale, float x, float y);
    void project();
    void setTarget(float x, float y);
    void setPosition(float x, float y);
    virtual void onUpdate();
    virtual void onDraw();
};

} // namespace gt2k_menu
#endif
