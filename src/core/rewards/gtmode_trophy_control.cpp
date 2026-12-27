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
#include "core/rewards/consolation_control.h"
#include "core/menu/menu_entry.h"
#include "core/menu/menu_se.h"
#include "core/rewards/prize_items.h"
#include "core/rewards/race_prize.h"
#include "core/rewards/saved_game.h"
#include "core/system/pdistd_heap.h"
#include "core/system/pdistd_print_format.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();
void formatCreditsString(char *out, long long credits);
const char *formatRankOrdinal(int rank);

namespace gameAudio {
void stopPlayback();
}

namespace gt2k_menu {

extern MenuEntry_24 g_gtmodeMiniRecords[5];

void initLoggerRender();

// The European release takes its ordinals from the translated rank names.
Item *createRankItem(MiniPrizeControlBase *control, const PageResources *resources, int, const ItemDef *def) {
    char buf[64];
    int texture = itemTexture(resources, def);
    int place = control->place();
    if (place >= 0) {
#if GT3_MULTI_LANGUAGE_BOOT
        pdistd::sprintf(buf, "%s", formatRankOrdinal(place + 1));
#else
        switch (place) {
        case 0:
            pdistd::sprintf(buf, "1st");
            break;
        case 1:
            pdistd::sprintf(buf, "2nd");
            break;
        case 2:
            pdistd::sprintf(buf, "3rd");
            break;
        default:
            pdistd::sprintf(buf, "%dth", place + 1);
            break;
        }
#endif
    } else {
        pdistd::sprintf(buf, GT3_NO_TROPHY_MESSAGE);
    }
    Item *item = new Item(reinterpret_cast<int>(def), texture);
    item->setText(buf);
    return item;
}

Item *createPrizeMoneyItem(MiniPrizeControlBase *control, const PageResources *resources, int, const ItemDef *def) {
    char creditsBuf[64];
    char buf[128];
    int texture = itemTexture(resources, def);
    formatCreditsString(creditsBuf, control->prizeMoney());
    pdistd::sprintf(buf, "Get Cr. %s", creditsBuf);
    Item *item = new Item(reinterpret_cast<int>(def), texture);
    item->setText(buf);
    return item;
}

Item *createBonusMoneyItem(TrophyGetControl *control, const PageResources *resources, int, const ItemDef *def) {
    char creditsBuf[64];
    char buf[128];
    int texture = itemTexture(resources, def);
    formatCreditsString(creditsBuf, control->prizeMoney());
    pdistd::sprintf(buf, "Get Cr. %s", creditsBuf);
    Item *item = new Item(reinterpret_cast<int>(def), texture);
    item->setText(buf);
    return item;
}

void GTmodeTrophyControl::loadPage() {
    loadControlPage(&m_pageManager, "menu/gtmode_mini.mbl");
    MiniPrize *prize = &m_prize;
    int memory = reinterpret_cast<int>(m_prizeMemory);
    prize->active = 0;
    prize->visible = 0;
    prize->load(&m_award, memory, 0x32000, 1);
}

void GTmodeTrophyControl::unloadPage() {
    unloadControlPage(&m_pageManager);
}

void GTmodeTrophyControl::init() {
    registerControllers();
    onUpdate();
    m_render.initRoot();
    m_render.setClearMode(1, 0);
    m_render.setFadeEnabled(0);
    m_pageManager.reset(m_render.getRoot(), 0);
    m_pageManager.setRecordsInline(reinterpret_cast<PageRecord *>(g_gtmodeMiniRecords), 5, reinterpret_cast<int>(this));
    m_pageManager.setEventsInline(0, 0, this);
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void GTmodeTrophyControl::finish() {
    gameAudio::stopPlayback();
    updateControl(&m_pageManager);
    m_render.termRoot();
    setPageMode(2);
    unregisterControllers();
}

void GTmodeTrophyControl::runPage() {
    playMenuSe(23, 0, 1);
    onUpdate();
    RecordsNavigation *nav = navigation();
    resetReplayOwner(nav, 1);
    nav->open("gtmode_mini", 0);
    nav->enter(0);
    while (!m_pageManager.isDone()) {
        if (m_counter.isFinished()) {
            resetReplayOwner(nav, 0);
        }
        nav->update();
        onUpdate();
    }
    nav->close();
}

void GTmodeTrophyControl::execute() {
    loadPage();
    init();
    runPage();
    finish();
    unloadPage();
}

static const int PrizeModelBytes = 0x32000;
static const int MenuHeapBytes = 0x40000;

// Shows the trophy page for a finished race and pays the prize money.
// Returns 0 when the race earns no page or there is no memory to show it.
int launchRacePrize(int money, int place, int category, int consolation) {
    if (money < 0) return 0;
    if (category < PRIZE_ARCADE_EASY || category > PRIZE_GTMODE_SPECIAL) return 0;
    bool arcade = category <= PRIZE_ARCADE_SPECIAL;
    if (arcade) {
        if (!isPodium(place)) return 0;
    } else {
        if (money == 0) return 0;
    }

    initLoggerRender();
    void *prizeMemory = pdistd::memalign(64, PrizeModelBytes);
    void *heap = pdistd::memalign(64, MenuHeapBytes);
    if (!heap || !prizeMemory) {
        if (heap) pdistd::free(heap);
        if (prizeMemory) pdistd::free(prizeMemory);
        return 0;
    }
    allocShortmenuHeap(heap, MenuHeapBytes);

    if (arcade) {
        ArcadeTrophyControl ctrl(place, category, prizeMemory);
        ctrl.execute();
        setPageMode(1);
        ++savedGame()->status.trophies;
        if (place == PRIZE_GOLD) {
            switch (category) {
            case PRIZE_ARCADE_EASY: savedGame()->status.secondFlags |= PODIUM_ARCADE_EASY_GOLD; break;
            case PRIZE_ARCADE_NORMAL: savedGame()->status.secondFlags |= PODIUM_ARCADE_NORMAL_GOLD; break;
            case PRIZE_ARCADE_HARD: savedGame()->status.secondFlags |= PODIUM_ARCADE_HARD_GOLD; break;
            case PRIZE_ARCADE_SPECIAL: savedGame()->status.secondFlags |= PODIUM_ARCADE_SPECIAL_GOLD; break;
            }
        }
    } else {
        if (!isPodium(place) || consolation) {
            ConsolationControl ctrl(place, category, money, prizeMemory);
            ctrl.execute();
            savedGame()->status.secondFlags |= PODIUM_CONSOLATION;
        } else {
            GTmodeTrophyControl ctrl(place, category, money, prizeMemory);
            ctrl.execute();
            ++savedGame()->status.trophies;
            if (category == PRIZE_GTMODE_EASY) {
                switch (place) {
                case PRIZE_GOLD: savedGame()->status.secondFlags |= PODIUM_GTMODE_EASY_GOLD; break;
                case PRIZE_SILVER: savedGame()->status.secondFlags |= PODIUM_GTMODE_EASY_SILVER; break;
                case PRIZE_BRONZE: savedGame()->status.secondFlags |= PODIUM_GTMODE_EASY_BRONZE; break;
                }
            } else if (category == PRIZE_GTMODE_NORMAL) {
                switch (place) {
                case PRIZE_GOLD: savedGame()->status.secondFlags |= PODIUM_GTMODE_NORMAL_GOLD; break;
                case PRIZE_SILVER: savedGame()->status.secondFlags |= PODIUM_GTMODE_NORMAL_SILVER; break;
                case PRIZE_BRONZE: savedGame()->status.secondFlags |= PODIUM_GTMODE_NORMAL_BRONZE; break;
                }
            } else if (category == PRIZE_GTMODE_HARD) {
                switch (place) {
                case PRIZE_GOLD: savedGame()->status.secondFlags |= PODIUM_GTMODE_HARD_GOLD; break;
                case PRIZE_SILVER: savedGame()->status.secondFlags |= PODIUM_GTMODE_HARD_SILVER; break;
                case PRIZE_BRONZE: savedGame()->status.secondFlags |= PODIUM_GTMODE_HARD_BRONZE; break;
                }
            } else if (category == PRIZE_GTMODE_SPECIAL) {
                switch (place) {
                case PRIZE_GOLD: savedGame()->status.secondFlags |= PODIUM_GTMODE_SPECIAL_GOLD; break;
                case PRIZE_SILVER: savedGame()->status.secondFlags |= PODIUM_GTMODE_SPECIAL_SILVER; break;
                case PRIZE_BRONZE: savedGame()->status.secondFlags |= PODIUM_GTMODE_SPECIAL_BRONZE; break;
                }
            }
        }
        savedGame()->status.prizeMoney += money;
        savedGame()->status.money += money;
        setPageMode(1);
    }

    freeShortmenuHeap();
    pdistd::free(heap);
    pdistd::free(prizeMemory);
    return 1;
}

static const float RankTextScale = 1.25f;

MenuEntry_24 g_gtmodeMiniRecords[5] __attribute__((section(".bss"))) = {
    MenuEntry_24("count", (void *)createGtmodeCounterItem),
    MenuEntry_24("count_shadow", (void *)createGtmodeShadowItem),
    MenuEntry_24("get_money_disp", (void *)createGtmodeRemainItem),
    MenuEntry_24("rank_disp", (void *)createRankItem, (int)&RankTextScale, (int)&RankTextScale),
    MenuEntry_24("render_model", (void *)createGtmodeTrophyItem),
};

} // namespace gt2k_menu
