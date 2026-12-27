#include <new>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/operator_list.h"
#include "core/graphics/prize_matrix.h"
#include "core/hud/prize_model_context_types.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/paged_control_base.h"
#include "core/rewards/prize_control_base.h"
#include "prize_counter_items.h"
#include "core/rewards/trophy_get_control.h"
#include "core/rewards/prize_control.h"
#include "core/garage/garage_random.h"
#include "core/menu/menu_command.h"
#include "core/menu/menu_entry.h"
#include "core/menu/menu_se.h"
#include "core/menu/object.h"
#include "core/rewards/prize_items.h"
#include "core/rewards/race_prize.h"
#include "core/rewards/saved_game.h"
#include "core/rewards/trophy_selection.h"
#include "core/system/pdistd_heap.h"
#include "core/system/video_mode.h"

namespace gt2k_menu {
class DelayItem : public Item {
public:
    virtual ~DelayItem() {}
};
class GetMoneyItem : public Item {
public:
    virtual ~GetMoneyItem() {}
};
} // namespace gt2k_menu

void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();

namespace gameAudio {
void stopPlayback();
}

namespace gt2k_menu {

extern MenuEntry_24 g_trophyGetRecords[4];
extern const char *trophyGetMessages[];
extern const MenuCommand trophyGetAnimation[];

void initLoggerRender();

void TrophyGetControl::loadPage(int trophyIndex) {
    loadControlPage(&m_pageManager, "menu/trophy_get.mbl");
    TrophySelection trophy;
    char path[128];
    trophy.selectRandom(trophyIndex);
    switch (trophy.index) {
    case 0: savedGame()->status.firstFlags |= TROPHY_CHAMPIONSHIP_0; break;
    case 1: savedGame()->status.firstFlags |= TROPHY_CHAMPIONSHIP_1; break;
    case 2: savedGame()->status.firstFlags |= TROPHY_CHAMPIONSHIP_2; break;
    case 3: savedGame()->status.firstFlags |= TROPHY_CHAMPIONSHIP_3; break;
    case 4: savedGame()->status.firstFlags |= TROPHY_CHAMPIONSHIP_4; break;
    case 5: savedGame()->status.firstFlags |= TROPHY_CHAMPIONSHIP_5; break;
    case 6: savedGame()->status.firstFlags |= TROPHY_CHAMPIONSHIP_6; break;
    case 7: savedGame()->status.firstFlags |= TROPHY_CHAMPIONSHIP_7; break;
    case 8: savedGame()->status.firstFlags |= TROPHY_CHAMPIONSHIP_8; break;
    case 9: savedGame()->status.firstFlags |= TROPHY_CHAMPIONSHIP_9; break;
    }
    trophy.formatPath(path);
    m_prize.load(path, 0, 0, 0);
}

void TrophyGetControl::unloadPage() {
    unloadControlPage(&m_pageManager);
    m_prize.release();
}

void TrophyGetControl::init() {
    registerControllers();
    onUpdate();
    m_render.initRoot();
    m_render.setClearMode(1, 0);
    m_render.setFadeEnabled(0);
    playMenuSe(24, 0, 1);
    m_pageManager.reset(m_render.getRoot(), 0);
    m_pageManager.setRecordsInline(reinterpret_cast<PageRecord *>(g_trophyGetRecords), 4, reinterpret_cast<int>(this));
    m_pageManager.setEventsInline(0, 0, this);
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void TrophyGetControl::finish() {
    gameAudio::stopPlayback();
    updateControl(&m_pageManager);
    m_render.termRoot();
    setPageMode(2);
    unregisterControllers();
}

void TrophyGetControl::runPage() {
    RecordsNavigation *nav = navigation();
    resetReplayOwner(nav, 1);
    nav->open("trophy_get", 0);
    nav->enter(0);
    PageResources *resources = m_pageManager.getResources();
    Object *message = findNamedPageItem(resources, trophyGetMessages[0], 0);
    if (message != 0) {
        message->attachTo(m_pageManager.getRoot());
        setPageMode(3 * VideoFrameRate);
        message->broadcastEvent(const_cast<MenuCommand *>(trophyGetAnimation));
        setPageMode(VideoFrameRate * 3 / 2);
    }
    message = findNamedPageItem(resources, trophyGetMessages[1], 0);
    if (message != 0) {
        message->attachTo(m_pageManager.getRoot());
        setPageMode(VideoFrameRate);
    }
    int phase = 0;
    while (!m_pageManager.isDone()) {
        // The Japanese release has no garage random stream to advance.
#if GT3_GARAGE_RANDOM_STREAM
        advanceGarageRandom(1);
#endif
        switch (phase) {
        case 0:
            if (m_counter.isFinished()) {
                phase = 1;
            }
            break;
        case 1: {
            setPageMode(VideoFrameRate / 4);
            phase = 2;
            Object *closing = findNamedPageItem(resources, trophyGetMessages[2], 0);
            closing->attachTo(m_pageManager.getRoot());
            break;
        }
        case 2:
            resetReplayOwner(nav, 0);
            break;
        }
        nav->update();
        onUpdate();
    }
    nav->close();
}

// Fades the first item out, then removes it.
const MenuCommand trophyGetAnimation[] = {
    { MenuCommand::FadeColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, -1.0f, 1.0f }, 1 },
    { MenuCommand::Kill, { 0 }, 0, 0, { 0.0f }, 1 },
};

void TrophyGetControl::execute(int trophy) {
    loadPage(trophy);
    init();
    runPage();
    finish();
    unloadPage();
}

// Shows the page for a championship trophy, one of the ten or a random one, and pays its prize money.
// Returns 0 when there is no memory to show it.
int launchTrophyGet(int prize, int trophy) {
    shuffleGarageRandomIfSupported();
    initLoggerRender();
    void *heap = pdistd::memalign(64, 0x100000);
    if (!heap) return 0;
    allocShortmenuHeap(heap, 0x100000);
    {
        TrophyGetControl ctrl(prize);
        ctrl.execute(trophy);
        savedGame()->status.money += prize;
        savedGame()->status.prizeMoney += prize;
        ++savedGame()->status.trophies;
        setPageMode(1);
    }
    freeShortmenuHeap();
    pdistd::free(heap);
    return 1;
}

// Vestigial prefix retained in retail .sdata between "Cr. %s" and "mess0".
const char *trophyGetPrefix = "Get";

// Page items shown one after the other when a trophy is awarded.
const char *trophyGetMessages[] = { "mess0", "get_mess", "mess1" };

MenuEntry_24 g_trophyGetRecords[4] __attribute__((section(".bss"))) = {
    MenuEntry_24("count", (void *)createTrophyCounterItem),
    MenuEntry_24("count_shadow", (void *)createTrophyShadowItem),
    MenuEntry_24("get_money_disp", (void *)createTrophyRemainItem),
    MenuEntry_24("render_model", (void *)createChampionShipTrophyItem),
};

} // namespace gt2k_menu
