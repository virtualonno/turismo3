#include <new>
#include "race_result.h"
#include "core/race/race_event_queue.h"
#include "core/system/control.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"

struct ResultEventQueueView {
    unsigned char reserved[0x84];
    RaceEventQueue queue;
};

// The state every race result starts from, and how the race modes read it.
void RaceResultBase::initialize(ResultContext *, int) { complete = 0; }

void RaceResultBase::update(ResultContext *context, Control *) {
    int count = reinterpret_cast<unsigned char *>(context)[0x889];
    for (int i = 0; i < count; i++) {
        int car = 0;
        if (reinterpret_cast<ResultEventQueueView *>(context)->queue.peek(5, &car, i)) {
            carFinished(context, car);
            if (ownsCar(car) && !complete)
                finishResult(context);
        }
    }
}

int RaceResultBase::ownsCar(int car) const { return car == carIndex; }

void RaceResultBase::finishResult(ResultContext *) {
    complete = 1;
}

int RaceResultBase::findPosition(const ResultContext *context) const {
    int position = 0;
    for (Standing *entry = context->standings->first; entry; entry = entry->next) {
        if (entry->carIndex == carIndex)
            return position;
        ++position;
    }
    return -1;
}

// Results that list finishers override this; the base only waits for its own car.
void RaceResultBase::carFinished(ResultContext *, int) {}

int RaceResultBase::isComplete() const { return complete; }

int RaceResultBase::car() const { return carIndex; }

void RaceResultBase::setCar(int index) { carIndex = index; }

void RaceResultBase::draw(Surface *, void *) {}

void RaceResultBase::reset() {}

__asm__(".comm __ti14RaceResultBase,8,8");

extern "C" {
extern int __ti14RaceResultBase[2];

struct RaceResultBaseDispatchBlock {
    VirtualSlot slots[9];
    char rttiRaceResultBase[24];
};

extern const VirtualSlot raceResultBaseVtable[] __asm__("_vt$14RaceResultBase");
extern const RaceResultBaseDispatchBlock raceResultBaseDispatchBlock __asm__("_vt$14RaceResultBase");

struct RaceResultBaseLayout {
    int complete;
    int carIndex;
    const VirtualSlot *vtable;
};

void destroyRaceResultBase(RaceResultBaseLayout *result, int flags) __asm__("_$_14RaceResultBase");
void destroyRaceResultBase(RaceResultBaseLayout *result, int flags) {
    result->vtable = raceResultBaseVtable;
    if (flags & 1)
        __builtin_delete(result);
}

RaceResultBaseLayout *constructRaceResultBase(RaceResultBaseLayout *result) __asm__("__14RaceResultBase");
RaceResultBaseLayout *constructRaceResultBase(RaceResultBaseLayout *result) {
    result->complete = 0;
    result->carIndex = 0;
    result->vtable = raceResultBaseVtable;
    return result;
}

void *__tf14RaceResultBase() {
    if (!__ti14RaceResultBase[0])
        __rtti_user(__ti14RaceResultBase, raceResultBaseDispatchBlock.rttiRaceResultBase);
    return __ti14RaceResultBase;
}

void slot___tf14RaceResultBase() __asm__("__tf14RaceResultBase");
void slot__$_14RaceResultBase() __asm__("_$_14RaceResultBase");
void slot_initialize__14RaceResultBaseP13ResultContexti() __asm__("initialize__14RaceResultBaseP13ResultContexti");
void slot_reset__14RaceResultBase() __asm__("reset__14RaceResultBase");
void slot_watchFinishes__15RaceResultStepsP13ResultContextP7Control() __asm__("watchFinishes__15RaceResultStepsP13ResultContextP7Control");
void slot_draw__14RaceResultBaseP7Surface() __asm__("draw__14RaceResultBaseP7Surface");
void slot_carFinished__14RaceResultBaseP13ResultContexti() __asm__("carFinished__14RaceResultBaseP13ResultContexti");
void slot_finish__14RaceResultBase() __asm__("finish__14RaceResultBase");
void slot_ownsCar__C14RaceResultBasei() __asm__("ownsCar__C14RaceResultBasei");
}

const RaceResultBaseDispatchBlock raceResultBaseDispatchBlock __attribute__((aligned(8))) = {
    {
        VIRTUAL_SLOT(__tf14RaceResultBase),
        VIRTUAL_SLOT(_$_14RaceResultBase),
        VIRTUAL_SLOT(initialize__14RaceResultBaseP13ResultContexti),
        VIRTUAL_SLOT(reset__14RaceResultBase),
        VIRTUAL_SLOT(watchFinishes__15RaceResultStepsP13ResultContextP7Control),
        VIRTUAL_SLOT(draw__14RaceResultBaseP7Surface),
        VIRTUAL_SLOT(carFinished__14RaceResultBaseP13ResultContexti),
        VIRTUAL_SLOT(finish__14RaceResultBase),
        VIRTUAL_SLOT(ownsCar__C14RaceResultBasei),
    },
    "14RaceResultBase",
};
