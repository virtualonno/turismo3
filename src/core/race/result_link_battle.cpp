#include <new>
#include "race_result.h"
#include "core/race/race_event_queue.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"

static const float resultFrame = 1.0f / VideoFrameRate;

static inline void postResultDone(ResultContext *context) {
    reinterpret_cast<RaceEventQueue *>(reinterpret_cast<unsigned char *>(context) + 0x84)->post(1, 0, 0);
}

void ResultLinkBattle::initialize(ResultContext *context, int replay) {
    ResultArcade::initialize(context, replay);
    timeout = remaining = 20.0f;
    counting = 0;
}

void ResultLinkBattle::update(ResultContext *context, Control *control) {
    ResultArcade::update(context, control);
    if (counting) {
        timeout -= resultFrame;
        if (timeout < 0.0f && !complete)
            finishResult(context);
    }
}

void ResultLinkBattle::advancePanel(ResultContext *context, int) {
    if (!window.finished())
        return;
    if (waiting || timeout < 0.0f)
        remaining -= resultFrame;
    if (remaining < 0.0f)
        postResultDone(context);
}

void ResultLinkBattle::carFinished(ResultContext *context, int index) {
    counting = 1;
    ResultArcade::carFinished(context, index);
}

__asm__(".comm __ti16ResultLinkBattle,12,8");

extern "C" {
void *resultArcadeTypeInfo() __asm__("__tf12ResultArcade");
extern int __ti12ResultArcade[3];
extern int __ti16ResultLinkBattle[3];
extern const char linkResultDispatchBytes[] __asm__("LinkResultDispatch");

void *__tf16ResultLinkBattle() {
    if (!__ti16ResultLinkBattle[0]) {
        resultArcadeTypeInfo();
        __rtti_si(__ti16ResultLinkBattle, linkResultDispatchBytes + 0x58, __ti12ResultArcade);
    }
    return __ti16ResultLinkBattle;
}

extern char RaceResultBaseDispatch[] __asm__("_vt$14RaceResultBase");
void destroyResultWindow(void *, int) __asm__("_$_12ResultWindow");

struct LinkResultObject {
    unsigned char base[8];
    char *vtable;
    unsigned char resultWindow[1];
};

void destroyLinkBattleResult(LinkResultObject *result, int flags) __asm__("_$_16ResultLinkBattle");
void destroyLinkBattleResult(LinkResultObject *result, int flags) {
    destroyResultWindow(result->resultWindow, 2);
    result->vtable = RaceResultBaseDispatch;
    if (flags & 1)
        __builtin_delete(result);
}

extern char operatorBaseType[] __asm__("__tiQ29gt2k_menu8Operator");
extern char operatorCellTypeInfo[] __asm__("__tiQ29gt2k_menut4Cell1ZQ29gt2k_menu14OperatorHolder");

void slot___tf16ResultLinkBattle() __asm__("__tf16ResultLinkBattle");
void slot__$_16ResultLinkBattle() __asm__("_$_16ResultLinkBattle");
void slot_initialize__16ResultLinkBattleP13ResultContexti() __asm__("initialize__16ResultLinkBattleP13ResultContexti");
void slot_resetPanel__16ResultArcadeView() __asm__("resetPanel__16ResultArcadeView");
void slot_advance__16ResultLinkBattleP13ResultContext() __asm__("advance__16ResultLinkBattleP13ResultContext");
void slot_drawPanel__16ResultArcadeViewP7Surface() __asm__("drawPanel__16ResultArcadeViewP7Surface");
void slot_buildRanking__16ResultLinkBattleP13ResultContext() __asm__("buildRanking__16ResultLinkBattleP13ResultContext");
void slot_showPanel__16ResultArcadeView() __asm__("showPanel__16ResultArcadeView");
void slot_ownsCar__C14RaceResultBasei() __asm__("ownsCar__C14RaceResultBasei");
void slot_advanceLink__16ResultArcadeViewP13ResultContext() __asm__("advanceLink__16ResultArcadeViewP13ResultContext");
void slot_updateRaceResultRow() __asm__("updateRaceResultRow");
}

struct LinkResultDispatchBlock {
    VirtualSlot slots[11];
    char rttiLinkBattle[24];
    char rttiResultTermBar[16];
    char rttiResultTitleBar[24];
    char rttiRaceMenuSelectWindow[24];
    char rttiRaceMenuWindow[24];
    char rttiRaceMenuButton[24];
    char rttiOperatorList[32];
    char rttiListOperatorHolder[56];
    char rttiOperatorHolder[32];
    void *operatorBase;
    unsigned int operatorBaseFlags;
    void *operatorCell;
    unsigned int operatorCellFlags;
    char rttiCellOperatorHolder[56];
    char rttiRaceCameraBase[24];
    char rttiUnitArena64[24];
    char rttiOperator[24];
    char rttiBadAlloc[16];
};

extern const LinkResultDispatchBlock LinkResultDispatch __attribute__((aligned(8))) = {
    {
        VIRTUAL_SLOT(__tf16ResultLinkBattle),
        VIRTUAL_SLOT(_$_16ResultLinkBattle),
        VIRTUAL_SLOT(initialize__16ResultLinkBattleP13ResultContexti),
        VIRTUAL_SLOT(resetPanel__16ResultArcadeView),
        VIRTUAL_SLOT(advance__16ResultLinkBattleP13ResultContext),
        VIRTUAL_SLOT(drawPanel__16ResultArcadeViewP7Surface),
        VIRTUAL_SLOT(buildRanking__16ResultLinkBattleP13ResultContext),
        VIRTUAL_SLOT(showPanel__16ResultArcadeView),
        VIRTUAL_SLOT(ownsCar__C14RaceResultBasei),
        VIRTUAL_SLOT(advanceLink__16ResultArcadeViewP13ResultContext),
        VIRTUAL_SLOT(updateRaceResultRow),
    },
    "16ResultLinkBattle",
    "13ResultTermBar",
    "14ResultTitleBar",
    "20RaceMenuSelectWindow",
    "14RaceMenuWindow",
    "14RaceMenuButton",
    "Q29gt2k_menu12OperatorList",
    "Q29gt2k_menut4List1ZQ29gt2k_menu14OperatorHolder",
    "Q29gt2k_menu14OperatorHolder",
    operatorBaseType,
    0x40000000U,
    operatorCellTypeInfo,
    0x40000028U,
    "Q29gt2k_menut4Cell1ZQ29gt2k_menu14OperatorHolder",
    "14RaceCameraBase",
    "t9UnitArena1Ui64",
    "Q29gt2k_menu8Operator",
    "bad_alloc",
};
