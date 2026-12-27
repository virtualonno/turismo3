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
#include "core/rewards/prize_control_base_type.h"
#include "prize_counter_items.h"
#include "core/rewards/trophy_get_control_type.h"
#include "core/rewards/consolation_control.h"
#include "core/menu/menu_entry.h"
#include "core/menu/menu_se.h"
#include "core/rewards/prize_items.h"

namespace gameAudio {
void stopPlayback();
}

namespace gt2k_menu {

extern MenuEntry_24 g_consolationRecords[5];

void ConsolationControl::loadPage() {
    loadControlPage(&m_pageManager, "menu/consolation_prize.mbl");
    MiniPrize *prize = &m_prize;
    int memory = reinterpret_cast<int>(m_prizeMemory);
    prize->active = 0;
    prize->visible = 0;
    prize->load(&m_award, memory, 0x32000, 1);
}

void ConsolationControl::unloadPage() {
    unloadControlPage(&m_pageManager);
}

void ConsolationControl::init() {
    registerControllers();
    onUpdate();
    m_render.initRoot();
    m_render.setFadeEnabled(0);
    m_pageManager.reset(m_render.getRoot(), 0);
    m_pageManager.setRecordsInline(reinterpret_cast<PageRecord *>(g_consolationRecords), 5, reinterpret_cast<int>(this));
    m_pageManager.setEventsInline(0, 0, this);
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void ConsolationControl::finish() {
    gameAudio::stopPlayback();
    updateControl(&m_pageManager);
    m_render.termRoot();
    setPageMode(2);
    unregisterControllers();
}

void ConsolationControl::runPage() {
    playMenuSeEx(23, 0, 1);
    onUpdate();
    RecordsNavigation *nav = navigation();
    resetReplayOwner(nav, 1);
    nav->open("consolation_prize", 0);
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

void ConsolationControl::execute() {
    loadPage();
    init();
    runPage();
    finish();
    unloadPage();
}

MenuEntry_24 g_consolationRecords[5] __attribute__((section(".bss"))) = {
    MenuEntry_24("count", (void *)createConsolationCounterItem),
    MenuEntry_24("count_shadow", (void *)createConsolationShadowItem),
    MenuEntry_24("get_money_disp", (void *)createConsolationRemainItem),
    MenuEntry_24("rank_disp", (void *)createRankItem),
    MenuEntry_24("render_model", (void *)createConsolationTrophyItem),
};

} // namespace gt2k_menu
