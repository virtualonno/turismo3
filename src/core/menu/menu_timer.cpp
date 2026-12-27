#include "core/system/virtual_slot.h"
#include "core/menu/menu_vtable_slots.h"

extern "C" {
void slot_getMenuTimerTypeInfo() __asm__("getMenuTimerTypeInfo");
void slot_destroyMenuTimer() __asm__("destroyMenuTimer");
void slot_updateMenuTimer() __asm__("updateMenuTimer");
}

// Timer's virtual table, under the name that units building a Timer in place refer to.
extern const VirtualSlot menuTimerDispatch[] __asm__("_vt$Q29gt2k_menu5Timer");
extern const VirtualSlot menuTimerDispatch[] = {
    VIRTUAL_SLOT(getMenuTimerTypeInfo),
    VIRTUAL_SLOT(destroyMenuTimer),
    VIRTUAL_SLOT(updateMenuTimer),
    VIRTUAL_SLOT(menuObjectOnDraw),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(onReserved__Q29gt2k_menu6Objecti),
};

struct MenuObject {
    MenuObject *prev;
    MenuObject *next;
    MenuObject *first;
    MenuObject *last;
    MenuObject *parent;
    int state;
    float priority;
    const void *vtable;
};

struct MenuTimer : MenuObject {
    void (*callback)(void *, void *);
    void *arg;
    int frames;
};

extern "C" void __Q29gt2k_menu6Object(void *);
extern "C" void markDead__Q29gt2k_menu6Object(void *);
extern "C" void _$_Q29gt2k_menu6Object(void *, int);
extern "C" void __dl__Q29gt2k_menu6ObjectPv(void *ptr);
extern "C" void *__tfQ29gt2k_menu6Object(void);

extern const char menuTimerTypeName[] = "Q29gt2k_menu5Timer";
extern int menuObjectTypeInfo[2] __asm__("__tiQ29gt2k_menu6Object");
__asm__(".comm menuTimerTypeInfo,16,16");

extern int menuTimerTypeInfo[4];

extern "C" void updateMenuTimer(MenuTimer *timer)
{
    if (--timer->frames < 0) {
        timer->callback(timer, timer->arg);
        markDead__Q29gt2k_menu6Object(timer);
    }
}

extern "C" void *constructMenuTimer(MenuTimer *timer, void (*callback)(void *, void *), void *arg, int frames)
{
    __Q29gt2k_menu6Object(timer);
    timer->callback = callback;
    timer->arg = arg;
    timer->frames = frames;
    timer->vtable = reinterpret_cast<const int *>(menuTimerDispatch);
    return timer;
}

extern "C" void *getMenuTimerTypeInfo(void)
{
    if (!menuTimerTypeInfo[0]) {
        __tfQ29gt2k_menu6Object();
        __rtti_si(menuTimerTypeInfo, menuTimerTypeName, menuObjectTypeInfo);
    }
    return menuTimerTypeInfo;
}

extern "C" void destroyMenuTimer(void *object, int flags)
{
    _$_Q29gt2k_menu6Object(object, 0);
    if (flags & 1)
        __dl__Q29gt2k_menu6ObjectPv(object);
}
