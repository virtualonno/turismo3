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
#include "core/rewards/license_get_control.h"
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

void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();

namespace gameAudio {
void stopPlayback();
}

namespace gt2k_menu {

extern MenuEntry_24 g_licenseGetRecords[1];

void initLoggerRender();

void LicenseGetControl::loadPage() {
    loadControlPage(&m_pageManager, "menu/lc_get.mbl");
    TrophySelection trophy;
    char path[128];
    trophy.selectFixed(m_license);
    trophy.formatPath(path);
    m_prize.load(path, 0, 0, 0);
}

void LicenseGetControl::unloadPage() {
    unloadControlPage(&m_pageManager);
    m_prize.release();
}

void LicenseGetControl::init() {
    registerControllers();
    onUpdate();
    m_render.initRoot();
    m_render.setClearMode(1, 0);
    m_render.setFadeEnabled(0);
    playMenuSe(33, 0, 1);
    m_pageManager.reset(m_render.getRoot(), 0);
    m_pageManager.setRecordsInline(reinterpret_cast<PageRecord *>(g_licenseGetRecords), 1, reinterpret_cast<int>(this));
    m_pageManager.setEventsInline(0, 0, this);
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void LicenseGetControl::finish() {
    gameAudio::stopPlayback();
    updateControl(&m_pageManager);
    m_render.termRoot();
    setPageMode(2);
    unregisterControllers();
}

// Fades the first item out, then removes it.
extern const MenuCommand licenseGetAnimation[] __attribute__((aligned(16))) = {
    { MenuCommand::FadeColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, -1.0f, 1.0f }, 1 },
    { MenuCommand::Kill, { 0 }, 0, 0, { 0.0f }, 1 },
};

// Page items shown one after the other when a license is awarded.
static const char *licenseGetMessages[6][2] = {
    { "b_mess0", "b_mess1" },
    { "a_mess0", "a_mess1" },
    { "ib_mess0", "ib_mess1" },
    { "ia_mess0", "ia_mess1" },
    { "s_mess0", "s_mess1" },
    { "d_mess0", "d_mess1" },
};

void LicenseGetControl::runPage() {
    const char **messages = 0;
    navigation()->open("license_get", 0);
    resetReplayOwner(navigation(), 1);
    navigation()->enter(0);
    switch (m_license) {
    case 0: messages = licenseGetMessages[0]; break;
    case 1: messages = licenseGetMessages[1]; break;
    case 2: messages = licenseGetMessages[2]; break;
    case 3: messages = licenseGetMessages[3]; break;
    case 4: messages = licenseGetMessages[4]; break;
    case 5: messages = licenseGetMessages[5]; break;
    }
    PageResources *resources = m_pageManager.getResources();
    Object *message = findNamedPageItem(resources, messages[0], 0);
    if (message != 0) {
        message->attachTo(m_pageManager.getRoot());
        setPageMode(VideoFrameRate * 4);
        message->broadcastEvent(const_cast<MenuCommand *>(licenseGetAnimation));
        setPageMode(VideoFrameRate * 2);
    }
    message = findNamedPageItem(resources, messages[1], 0);
    if (message != 0) {
        message->attachTo(m_pageManager.getRoot());
        setPageMode(VideoFrameRate);
    }
    resetReplayOwner(navigation(), 0);
    while (!m_pageManager.isDone()) {
        navigation()->update();
        onUpdate();
    }
    navigation()->close();
}

void LicenseGetControl::execute() {
    loadPage();
    init();
    runPage();
    finish();
    unloadPage();
}

// Shows the page for a license just earned and marks it as awarded.
// Returns 0 when there is no memory to show it.
int launchLicenseGet(int license) {
    initLoggerRender();
    void *heap = pdistd::memalign(64, 0x100000);
    if (!heap) return 0;
    allocShortmenuHeap(heap, 0x100000);
    {
        LicenseGetControl ctrl(license);
        ctrl.execute();
        setPageMode(1);
    }
    switch (license) {
    case 0: savedGame()->status.firstFlags |= TROPHY_LICENSE_B; break;
    case 1: savedGame()->status.firstFlags |= TROPHY_LICENSE_A; break;
    case 2: savedGame()->status.firstFlags |= TROPHY_LICENSE_IB; break;
    case 3: savedGame()->status.firstFlags |= TROPHY_LICENSE_IA; break;
    case 4: savedGame()->status.firstFlags |= TROPHY_LICENSE_S; break;
    case 5: savedGame()->status.firstFlags |= TROPHY_LICENSE_D; break;
    }
    freeShortmenuHeap();
    pdistd::free(heap);
    return 1;
}

MenuEntry_24 g_licenseGetRecords[1] __attribute__((section(".bss"))) = {
    MenuEntry_24("render_model", (void *)createLicenseTrophyItem),
};

} // namespace gt2k_menu
