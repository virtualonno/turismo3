#include "core/camera/camera_battle_watcher.h"
#include "core/camera/shot_bank.h"
#include "core/camera/shot_car.h"
#include "core/camera/shot_transition.h"
#include "core/race/slot_flags.h"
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
struct ShotPairState;
int initializeDualShot(ShotPairState *shot, int first, int second, int frames);

int chooseOnboardShot(ShotBank *bank, int index, ShotRace *race, Control *control, int configure)
    __asm__("selectOnboard__8ShotBankiiii");

// The start of the race that a race organization points to.
struct ShotRaceOwner {
    enum { StepsCars = 2 };
    unsigned char pad00[0x9784];
    int mode;
};

struct OrganizedShotRace {
    char pad00[60];
    ShotRaceOwner *owner;
    char pad40[60];
    int resultOption;
};

// Where the battle watcher sits in the header of a channel, after the slot flags.
enum { WatcherOffset = 32 };
enum { PreviousCar = 0x100000, NextCar = 0x200000, ChangeView = 0x400000 };
enum {
    TransitionFrames = VideoFrameRate / 4,
    BattleTransitionFrames = 2 * VideoFrameRate,
    StepFrames = 5 * VideoFrameRate
};

// Follows a car and the rival it battles; one race mode also steps between cars by itself.
int updateCarShot(ShotBank *bank, ShotRace *race, int, Control *control, int index) {
    int moved = 0;
    int cut = 0;
    int cutAllowed = 1;
    int tracked = 0;
    int replace = 0;
    int changed = 0;
    int car = -1;
    int result = 0;
    int controlled = bank->controlled[index] != 0;
    int rival = -1;
    OrganizedShotRace *organized = reinterpret_cast<OrganizedShotRace *>(race);
    int resultOption = organized->resultOption;
    int stepsCars = organized->owner->mode == ShotRaceOwner::StepsCars;
    int startPending = race->startDelay > 0;
    int buttons = 0;
    if (control) buttons = control->pressed();
    bank->controlled[index] = 0;

    int expired = 1;
    ++bank->cueFrame;
    if (!stepsCars) expired = 0;
    if (resultOption) expired = 0;
    if (bank->cueFrame < StepFrames) expired = 0;
    if (expired && bank->needsViewChange(index, race, 1)) {
        bank->cueFrame = 0;
        cutAllowed = 0;
        replace = ShotBank::ReplaceShot;
        buttons |= PreviousCar;
    }

    ShotChannel *channel = &bank->channels[index];
    ShotState *selection = &channel->selection;
    ShotPairState *pair = reinterpret_cast<ShotPairState *>(selection);
    CameraBattleWatcher *watcher = reinterpret_cast<CameraBattleWatcher *>(channel->header + WatcherOffset);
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
    if (target || controlled) {
        if (target && selection->targets[0] != target) {
            moved = 1;
            car = target->index;
            cut = cutAllowed;
            changed = 1;
            if (bank->ranges[index].shown() == ShotRange::CourseView) changed = 0;
            rival = watcher->slots[car].getActiveTarget();
            if (startPending) changed = 1;
            bank->mode = ShotBank::BlendViews;
            bank->blend = 1.0f;
        }
        if (controlled) {
            car = selection->first;
            changed = 1;
        }
        if (car >= 0) {
            tracked = 1;
            switch (bank->ranges[index].start()) {
            case 0:
            case 3:
                rival = -1;
                break;
            default:
                rival = watcher->slots[car].getActiveTarget();
                break;
            }
            if (rival < 0) {
                if (initializeShotView(selection, car, TransitionFrames)) changed = 1;
            } else {
                if (initializeDualShot(pair, car, rival, TransitionFrames)) changed = 1;
            }
            if (cut) selection->elapsed = 1;
            watcher->cooldown[car] = TransitionFrames;
            refreshShot(reinterpret_cast<ShotTransition *>(selection));
        }
    } else {
        car = selection->first;
        switch (bank->ranges[index].start()) {
        case 0:
        case 3:
            break;
        default:
            if (watcher->slots[car].hasChanged()) {
                tracked = 1;
                rival = watcher->slots[car].getActiveTarget();
                if (rival < 0) {
                    if (initializeShotView(selection, car, BattleTransitionFrames)) changed = 1;
                } else {
                    if (initializeDualShot(pair, car, rival, BattleTransitionFrames)) changed = 1;
                }
                watcher->cooldown[car] = BattleTransitionFrames;
                refreshShot(reinterpret_cast<ShotTransition *>(selection));
            }
            break;
        }
    }
    if (buttons & ChangeView) {
        bank->ranges[index].view ^= 1;
        changed = 1;
    }

    if (bank->ranges[index].view) {
        ShotView *onboard = &bank->channels[index].onboard;
        int shot = onboard->selectedIndex();
        result = chooseOnboardShot(bank, index, race, control, changed);
        findPreviousTrackShot(reinterpret_cast<TrackShotCamera *>(onboard), shot, 8, 0);
    } else {
        int flags = ShotBank::FollowShot;
        if (changed || controlled) flags = ShotBank::FollowShot | ShotBank::TargetChanged;
        flags |= replace;
        result = bank->selectCourseCamera(index, race, control, flags);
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
    if (moved) slots->setSlot0(car, rival);
    if (tracked) slots->setSlot1(rival);
    if (result) slots->setSlot2(static_cast<signed char>(bank->channels[index].view->header[0]));
    if (controlled) slots->setSlot3(bank->ranges[index].start());
    return result;
}
