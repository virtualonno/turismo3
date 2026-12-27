#include "core/menu/object.h"

extern void playMenuSe(int soundId);

namespace gt2k_menu {

void playTimerCallback(void *, int id) {
    playMenuSe(id);
}

} // namespace gt2k_menu

void scheduleTumbleAction(void *parent, int arg, int frames) {
    gt2k_menu::Timer *t = new gt2k_menu::Timer(
        reinterpret_cast<void (*)(void *)>(gt2k_menu::playTimerCallback), reinterpret_cast<void *>(arg), frames);
    t->attachTo(static_cast<gt2k_menu::Object *>(parent));
}
