#include "core/camera/battle_focus.h"
#include "core/camera/shot_bank.h"
#include "core/camera/shot_car.h"
#include "core/camera/shot_channel.h"
#include "core/camera/shot_race_events.h"
#include "core/camera/shot_transition.h"
#include "core/system/control.h"
#include "core/system/pdistd_random.h"
#include "core/system/video_mode.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"

struct DesignerCameraState;
struct ReplayCameraArg;
struct ShotList;
struct ShotPairState;
struct TrackShotCamera;

ShotLink *nextShotCar(ShotBank *bank, ShotList *list, ShotLink *start);
ShotLink *previousShotCar(ShotBank *bank, ShotList *list, ShotLink *start);
int nextShotIndex(ShotBank *bank, ShotRace *race, int start);
void chooseCarShot(ShotBank *bank, int car, CameraSelector *selector);
void choosePairShot(ShotBank *bank, ShotRace *race, int index, CameraSelector *selector);
int initializeDualShot(ShotPairState *view, int first, int second, int frames);
void startDesignerCamera(DesignerCameraState *camera, ReplayCameraArg *arg);
void findPreviousTrackShot(TrackShotCamera *camera, int start, int mask, int required);
extern "C" int outsideDesignerView(DesignerCamera *camera, ShotState *state);

int chooseOnboardShot(ShotBank *bank, int index, ShotRace *race, Control *control, int configure)
    __asm__("selectOnboard__8ShotBankiiii");

enum { TransitionFrames = 2 * VideoFrameRate };

// Directs a channel by itself: follows the battles of a race, or steps between cars on request.
int updateAutomaticShot(ShotBank *bank, ShotRace *race, int, Control *control, int index) {
    int moved = 0;
    int retargeted = 0;
    int replace = 0;
    int rival = -1;
    int changed = 0;
    int car = -1;
    int result;
    int controlled = bank->controlled[index] != 0;
    int next = -1;
    int cut = 0;
    int buttons = 0;
    if (control) buttons = control->pressed();
    bank->controlled[index] = 0;

    ShotChannel *channel = &bank->channels[index];
    ShotState *selection = &channel->selection;
    CameraBattleWatcher *watcher = &reinterpret_cast<ShotChannelHeader *>(channel)->watcher;
    if (bank->ranges[index].end() == 0) {
        ShotLink *target = 0;
        ShotLink *current = race->grid->cars[selection->first];
        switch (buttons & (PreviousCar | NextCar)) {
        case PreviousCar:
            target = previousShotCar(bank, reinterpret_cast<ShotList *>(race->grid), current);
            break;
        case NextCar:
            target = nextShotCar(bank, reinterpret_cast<ShotList *>(race->grid), current);
            break;
        }
        if (target && target->index != selection->first) {
            next = target->index;
            cut = 1;
            changed = 1;
        }
    } else {
        CameraBattleFocus *focus = reinterpret_cast<CameraBattleFocus *>(channel->battleFocus);
        ShotView *designer = &channel->designer;
        int ready = designer->activate() != 0;
        if (!focus->pending) ready = 0;
        int waiting = watcher->cooldown[selection->first] > 0;
        if (waiting) ready = 0;
        if (ready && bank->needsViewChange(index, race, 0)) {
            next = focus->target;
            focus->commitTarget(reinterpret_cast<RaceBattleContext *>(race), watcher);
        }
    }

    if (next >= 0 || controlled) {
        if (next >= 0 && selection->first != next) {
            car = next;
            moved = 1;
            if (bank->ranges[index].shown()) changed = 1;
        }
        if (controlled) {
            car = selection->first;
            changed = 1;
        }
        if (car >= 0) {
            retargeted = 1;
            car = nextShotIndex(bank, race, car);
            rival = watcher->slots[car].getActiveTarget();
            if (rival >= 0 && !shotCarHasStatus3(bank, race->grid->cars[rival])) rival = -1;
            if (rival < 0) {
                if (initializeShotView(selection, car, TransitionFrames)) changed = 1;
            } else {
                if (initializeDualShot(reinterpret_cast<ShotPairState *>(selection), car, rival, TransitionFrames))
                    changed = 1;
            }
            if (cut) selection->elapsed = 1;
            watcher->cooldown[car] = TransitionFrames;
            refreshShot(reinterpret_cast<ShotTransition *>(selection));
            if (cut) {
                replace = ShotBank::ReplaceShot;
            } else {
                DesignerCamera *designer = &bank->channels[index].designer;
                if (outsideDesignerView(designer, selection) || designer->outside(race, selection)) {
                    replace = ShotBank::ReplaceShot;
                    postTestMessage(race, "ilegal target reset.\n");
                }
            }
        }
    } else {
        car = selection->first;
        int newBattle = watcher->slots[car].changed == 1;
        if (newBattle) {
            retargeted = 1;
            car = nextShotIndex(bank, race, car);
            rival = watcher->slots[car].getActiveTarget();
            if (rival >= 0 && !shotCarHasStatus3(bank, race->grid->cars[rival])) rival = -1;
            if (rival < 0) {
                if (initializeShotView(selection, car, TransitionFrames)) changed = 1;
            } else {
                if (initializeDualShot(reinterpret_cast<ShotPairState *>(selection), car, rival, TransitionFrames))
                    changed = 1;
            }
            watcher->cooldown[car] = TransitionFrames;
            refreshShot(reinterpret_cast<ShotTransition *>(selection));
        }
    }
    if (buttons & ChangeView) {
        bank->ranges[index].view ^= ShotRange::OnboardView;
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
            pdistd::nextRandom(&bank->seed);
            if (pdistd::randFloat01(&bank->seed) < 0.07f) {
                int other = reinterpret_cast<ShotTransition *>(selection)->targetIndex();
                if (other >= 0) {
                    DesignerCamera *designer = &bank->channels[index].designer;
                    startDesignerCamera(reinterpret_cast<DesignerCameraState *>(designer),
                                        reinterpret_cast<ReplayCameraArg *>(selection));
                    choosePairShot(bank, race, other, reinterpret_cast<CameraSelector *>(designer));
                    postTestMessage(race, "TEST : Automatic ONBOARD ");
                }
            }
        }
    }
    SlotFlags *slots = reinterpret_cast<SlotFlags *>(&bank->channels[index]);
    if (moved) slots->setSlot0(car, rival);
    if (retargeted) slots->setSlot1(rival);
    if (result) slots->setSlot2(static_cast<signed char>(bank->channels[index].view->header[0]));
    if (controlled) slots->setSlot3(bank->ranges[index].start());
    return result;
}
