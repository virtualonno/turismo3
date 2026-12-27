#include "race_result.h"
#include "core/race/race_event_queue.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"

static const float resultFrame = 1.0f / VideoFrameRate;

static inline void postResultDone(ResultContext *context) {
    reinterpret_cast<RaceEventQueue *>(reinterpret_cast<unsigned char *>(context) + 0x84)->post(1, 0, 0);
}

void Result2PBattle::initialize(ResultContext *context, int replay) {
    ResultArcade::initialize(context, replay);
    carIndex = -1;
}

int Result2PBattle::ownsCar(int) const {
    return 1;
}

void Result2PBattle::advancePanel(ResultContext *context, int) {
    if (!window.finished())
        return;
    remaining -= resultFrame;
    if (remaining < 0.0f)
        postResultDone(context);
}

__asm__(".comm __ti14Result2PBattle,12,8");

extern "C" {
void *resultArcadeTypeInfo() __asm__("__tf12ResultArcade");
extern int __ti12ResultArcade[3];
extern int __ti14Result2PBattle[3];
extern const char splitResultDispatchBytes[] __asm__("SplitResultDispatch");

void *__tf14Result2PBattle() {
    if (!__ti14Result2PBattle[0]) {
        resultArcadeTypeInfo();
        __rtti_si(__ti14Result2PBattle, splitResultDispatchBytes + 0x58, __ti12ResultArcade);
    }
    return __ti14Result2PBattle;
}

extern char RaceResultBaseDispatch[] __asm__("_vt$14RaceResultBase");
void destroyResultWindow(void *, int) __asm__("_$_12ResultWindow");

struct TwoPlayerResultObject {
    unsigned char base[8];
    char *vtable;
    unsigned char resultWindow[1];
};

void destroyTwoPlayerResult(TwoPlayerResultObject *result, int flags) __asm__("_$_14Result2PBattle");
void destroyTwoPlayerResult(TwoPlayerResultObject *result, int flags) {
    destroyResultWindow(result->resultWindow, 2);
    result->vtable = RaceResultBaseDispatch;
    if (flags & 1)
        __builtin_delete(result);
}

extern char operatorBaseType[] __asm__("__tiQ29gt2k_menu8Operator");
extern char operatorCellTypeInfo[] __asm__("__tiQ29gt2k_menut4Cell1ZQ29gt2k_menu14OperatorHolder");

void slot___tf14Result2PBattle() __asm__("__tf14Result2PBattle");
void slot__$_14Result2PBattle() __asm__("_$_14Result2PBattle");
void slot_initialize__14Result2PBattleP13ResultContexti() __asm__("initialize__14Result2PBattleP13ResultContexti");
void slot_resetPanel__16ResultArcadeView() __asm__("resetPanel__16ResultArcadeView");
void slot_advance__12ResultArcadeP13ResultContext() __asm__("advance__12ResultArcadeP13ResultContext");
void slot_drawPanel__16ResultArcadeViewP7Surface() __asm__("drawPanel__16ResultArcadeViewP7Surface");
void slot_buildRanking__12ResultArcadeP13ResultContext() __asm__("buildRanking__12ResultArcadeP13ResultContext");
void slot_showPanel__16ResultArcadeView() __asm__("showPanel__16ResultArcadeView");
void slot_expired__14Result2PBattle() __asm__("expired__14Result2PBattle");
void slot_advanceTwoPlayer__16ResultArcadeViewP13ResultContext() __asm__("advanceTwoPlayer__16ResultArcadeViewP13ResultContext");
void slot_updateRaceResultRow() __asm__("updateRaceResultRow");
}

struct SplitResultDispatchBlock {
    VirtualSlot slots[11];
    char rtti2PBattle[24];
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
    char rttiNextUnitArena64[24];
    char rttiNextBadAlloc[16];
};

extern const SplitResultDispatchBlock SplitResultDispatch __attribute__((aligned(16))) = {
    {
        VIRTUAL_SLOT(__tf14Result2PBattle),
        VIRTUAL_SLOT(_$_14Result2PBattle),
        VIRTUAL_SLOT(initialize__14Result2PBattleP13ResultContexti),
        VIRTUAL_SLOT(resetPanel__16ResultArcadeView),
        VIRTUAL_SLOT(advance__12ResultArcadeP13ResultContext),
        VIRTUAL_SLOT(drawPanel__16ResultArcadeViewP7Surface),
        VIRTUAL_SLOT(buildRanking__12ResultArcadeP13ResultContext),
        VIRTUAL_SLOT(showPanel__16ResultArcadeView),
        VIRTUAL_SLOT(expired__14Result2PBattle),
        VIRTUAL_SLOT(advanceTwoPlayer__16ResultArcadeViewP13ResultContext),
        VIRTUAL_SLOT(updateRaceResultRow),
    },
    "14Result2PBattle",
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
    "t9UnitArena1Ui64",
    "bad_alloc",
};
