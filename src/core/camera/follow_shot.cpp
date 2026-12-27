#include "core/camera/shot_bank.h"
#include "core/camera/shot_car.h"
#include "core/camera/shot_channel.h"
#include "core/camera/shot_transition.h"
#include "core/system/control.h"
#include "core/system/video_mode.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"

struct ShotList;
struct ShotTransition;
struct TrackShotCamera;

ShotLink *nextShotCar(ShotBank *bank, ShotList *list, ShotLink *start);
ShotLink *previousShotCar(ShotBank *bank, ShotList *list, ShotLink *start);
void chooseCarShot(ShotBank *bank, int car, CameraSelector *selector);
void findPreviousTrackShot(TrackShotCamera *camera, int start, int mask, int required);

int chooseOnboardShot(ShotBank *bank, int index, ShotRace *race, Control *control, int configure)
    __asm__("selectOnboard__8ShotBankiiii");
int chooseThirdShot(ShotBank *bank, int index, ShotRace *race, Control *control)
    __asm__("selectThird__8ShotBanki");

enum { TransitionFrames = VideoFrameRate / 4 };

// Lets the player step between cars and views while the shots of a channel follow a race.
int updateFollowShot(ShotBank *bank, ShotRace *race, int, Control *control, int index) {
    int moved = 0;
    int cut = 0;
    int car = -1;
    int result = 0;
    int changed = 0;
    int controlled = bank->controlled[index] != 0;
    int startPending = race->startDelay > 0;
    int buttons = 0;
    if (control) buttons = control->pressed();
    bank->controlled[index] = 0;

    ShotChannel *channel = &bank->channels[index];
    ShotState *selection = &channel->selection;
    CameraBattleWatcher *watcher = &reinterpret_cast<ShotChannelHeader *>(channel)->watcher;
    ShotLink *current = race->grid->cars[selection->first];
    ShotLink *target = 0;
    switch (buttons & (PreviousCar | NextCar)) {
    case PreviousCar:
        target = previousShotCar(bank, reinterpret_cast<ShotList *>(race->grid), current);
        break;
    case NextCar:
        target = nextShotCar(bank, reinterpret_cast<ShotList *>(race->grid), current);
        break;
    }
    if (bank->requestedCar >= 0) {
        target = race->grid->cars[bank->requestedCar];
        bank->requestedCar = -1;
    }
    if (target || controlled) {
        if (target && selection->targets[0] != target) {
            moved = 1;
            car = target->index;
            cut = 1;
            changed = 1;
            if (bank->ranges[index].shown() == ShotRange::CourseView) changed = 0;
            if (startPending) changed = 1;
        }
        if (controlled) {
            car = selection->first;
            changed = 1;
        }
        if (car >= 0) {
            initializeShotView(selection, car, TransitionFrames);
            if (cut) selection->elapsed = 1;
            watcher->cooldown[car] = TransitionFrames;
            refreshShot(reinterpret_cast<ShotTransition *>(selection));
            changed = 1;
        }
    }
    if (buttons & ChangeView) {
        if (++bank->ranges[index].view >= ShotRange::ViewCount)
            bank->ranges[index].view = ShotRange::CourseView;
        changed = 1;
    }

    switch (bank->ranges[index].view) {
    case ShotRange::ThirdView:
        result = chooseThirdShot(bank, index, race, control);
        break;
    case ShotRange::OnboardView: {
        ShotView *onboard = &bank->channels[index].onboard;
        int shot = onboard->selectedIndex();
        result = chooseOnboardShot(bank, index, race, control, changed);
        findPreviousTrackShot(reinterpret_cast<TrackShotCamera *>(onboard), shot, 8, 0);
        break;
    }
    case ShotRange::CourseView: {
        int flags = ShotBank::FollowShot;
        if (changed || controlled) flags = ShotBank::FollowShot | ShotBank::TargetChanged;
        result = bank->selectCourseCamera(index, race, control, flags);
        break;
    }
    }
    if (changed) result = 1;
    if (result) {
        resetShotTime(reinterpret_cast<ShotTransition *>(selection));
        ShotView *view = bank->channels[index].view;
        if (static_cast<signed char>(view->header[1]) == 1) {
            if (static_cast<signed char>(view->header[0]) == 0)
                chooseCarShot(bank, 1, reinterpret_cast<CameraSelector *>(&bank->channels[index].designer));
        }
    }
    SlotFlags *slots = reinterpret_cast<SlotFlags *>(&bank->channels[index]);
    if (moved) slots->setSlot0(car, -1);
    if (result) slots->setSlot2(static_cast<signed char>(bank->channels[index].view->header[0]));
    return result;
}
