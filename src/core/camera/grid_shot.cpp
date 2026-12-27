#include "core/camera/shot_bank.h"
#include "core/system/control.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include <new>

void setSlotShot(void *slot, int shot) __asm__("setSlot2__9SlotFlagsi");

struct OnboardChoice {
    const VirtualSlot *vtable;
    int current() {
        const VirtualSlot &slot = vtable[14];
        return reinterpret_cast<int (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

int chooseOnboardShot(ShotBank *bank, int index, ShotRace *race, Control *control, int configure)
    __asm__("selectOnboard__8ShotBankiiii");
int chooseSecondShot(ShotBank *bank, int index, ShotRace *race, Control *control)
    __asm__("selectSecond__8ShotBanki");

// Shows the on-board view until a second before the start, then cuts through the grid views.
int updateGridShot(ShotBank *bank, ShotRace *race, int, Control *control, int index) {
    if (control)
        control->pressed();
    int remaining = race->startDelay - VideoFrameRate;
    int changed;
    if (remaining < 0) {
        ShotChannel *channel = &bank->channels[index];
        OnboardChoice *onboard = reinterpret_cast<OnboardChoice *>(&channel->onboard);
        int before = onboard->current();
        changed = chooseOnboardShot(bank, index, race, control, 0);
        if (onboard->current() != before)
            changed = 1;
    } else {
        changed = chooseSecondShot(bank, index, race, control);
        if (remaining == 0 || remaining == VideoFrameRate || remaining == 2 * VideoFrameRate) {
            bank->mode = ShotBank::BlendViews;
            bank->blend = 1.0f;
        }
    }
    ShotChannel *slot = &bank->channels[index];
    if (changed)
        setSlotShot(slot, static_cast<signed char>(bank->channels[index].view->header[0]));
    return changed;
}
