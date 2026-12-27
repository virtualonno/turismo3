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
#include "core/rewards/prize_control.h"
#include "core/menu/menu_entry.h"
#include "core/menu/menu_se.h"
#include "core/rewards/prize_items.h"
#include "core/system/video_mode.h"

namespace gameAudio {
void stopPlayback();
}

namespace gt2k_menu {

static const int TROPHY_WAIT_FRAMES = 3 * VideoFrameRate;

extern MenuEntry_24 g_arcadeTrophyRecords[2];

int EventSelection::isArcade() const {
    switch (category) {
    case 1:
    case 2:
    case 3:
    case 4:
        return 1;
    default:
        return 0;
    }
}

void EventSelection::clear() {
    index = -1;
}

void EventSelection::select(int place, int group) {
    switch (group) {
    case 1: category = 1; break;
    case 2: category = 2; break;
    case 3: category = 3; break;
    case 4: category = 4; break;
    case 5: category = 5; break;
    case 6: category = 6; break;
    case 7: category = 7; break;
    case 8: category = 8; break;
    }
    switch (place) {
    case 0: index = 0; break;
    case 1: index = place; break;
    case 2: index = place; break;
    default: index = -1; break;
    }
}

void ArcadeTrophyControl::loadPage() {
    loadControlPage(&m_pageManager, "menu/arcade_mini.mbl");
    MiniPrize *prize = &m_prize;
    int memory = reinterpret_cast<int>(m_prizeMemory);
    prize->active = 0;
    prize->visible = 0;
    prize->load(&m_award, memory, 0x32000, 1);
}

void ArcadeTrophyControl::unloadPage() {
    unloadControlPage(&m_pageManager);
}

void ArcadeTrophyControl::init() {
    registerControllers();
    onUpdate();
    m_render.initRoot();
    m_render.setFadeEnabled(0);
    m_pageManager.reset(m_render.getRoot(), 0);
    m_pageManager.setRecordsInline(reinterpret_cast<PageRecord *>(g_arcadeTrophyRecords), 2, reinterpret_cast<int>(this));
    m_pageManager.setEventsInline(0, 0, this);
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void ArcadeTrophyControl::finish() {
    gameAudio::stopPlayback();
    updateControl(&m_pageManager);
    m_render.termRoot();
    setPageMode(2);
    unregisterControllers();
}

void ArcadeTrophyControl::runPage() {
    playMenuSe(23, 0, 1);
    onUpdate();
    navigation()->open("arcade_mini", 0);
    resetReplayOwner(navigation(), 1);
    navigation()->enter(0);
    setPageMode(TROPHY_WAIT_FRAMES);
    resetReplayOwner(navigation(), 0);
    while (!m_pageManager.isDone()) {
        navigation()->update();
        onUpdate();
    }
    navigation()->close();
}

void ArcadeTrophyControl::execute() {
    loadPage();
    init();
    runPage();
    finish();
    unloadPage();
}

static float rankScale = 1.25f;

MenuEntry_24 g_arcadeTrophyRecords[2] __attribute__((section(".bss"))) = {
    MenuEntry_24("rank_disp", (void *)createRankItem, (int)&rankScale, (int)&rankScale),
    MenuEntry_24("render_model", (void *)createArcadeTrophyItem),
};

} // namespace gt2k_menu
