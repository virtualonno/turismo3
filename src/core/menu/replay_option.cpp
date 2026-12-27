#include <new>
#include "game/ReplayOption.h"
#include "core/camera/shot_bank.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/hud/hud_texture.h"
#include "core/menu/menu_color.h"
#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/menu/records_menu_arg.h"
#include "core/race/camera_slots.h"
#include "core/race/replay_settings.h"
#include "core/system/control.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/race/race_menu_button.h"
#include "core/race/pause_menu.h"
#include "core/system/rtti_runtime.h"

extern void beginRaceMenu(Surface *surface);
extern void endRaceMenu();
extern void playMenuSe(int soundId);
extern void loadShotControls(void *shot, int player, int view);
extern void setShotControls(void *shot, int player, int view, int preset, int mode);

extern void loadReplayOptionColors(ReplayOption *option);
extern void createReplayOptionItems(ReplayOption *option);
extern void drawReplayOptionHighlight(ReplayOption *option);

extern "C" void loadMenuLayer(RaceMenuLayer *layer, RaceMenuPage *page, const char *name)
    __asm__("load__21RaceMenuLayerLoadViewP12RaceMenuPagePCc");

namespace gt2k_menu {

struct ColorTarget;
int readResourceColor(MenuColor *out, const PageResources *res, const char *name, int index);
void fillColors(const MenuColor *color, ColorTarget *target);

} // namespace gt2k_menu

// What each replay camera allows: its targets, and whether choosing it turns the music on.
struct ReplayCameraSlot {
    signed char targetMask;
    signed char usesMusic;
    signed char defaultTarget;

    int allows(int target) const { return (targetMask >> target) & 1; }
};

static inline ReplaySettings *replaySettings() {
    return reinterpret_cast<ReplaySettings *>(&gt2k_game::getGameStatus()->soundConfig);
}

static inline ReplayCameraSlot *replayCameraSlot(CameraDirectorStorage *cameras, int index) {
    return reinterpret_cast<ReplayCameraSlot *>(
        reinterpret_cast<CameraSlotOwner *>(cameras)->slot(index));
}

static const char *s_replayOptionItemNames[16] = {
    "mode_traditional",
    "mode_avantgarde",
    "mode_broadcast",
    "mode_crs",
    "item_easymeter",
    "item_carname",
    "item_time",
    "item_map",
    "item_steering",
    "item_tire",
    "item_accel",
    "target_manual",
    "target_top",
    "target_auto",
    "sound_bgm",
    "sound_se",
};

static const char *s_replayOption2pItemNames[3] = {
    "screen_single",
    "screen_v_split",
    "screen_h_split",
};

static const char *s_replayOptionColorNames[5] = {
    "color_off",
    "color_on",
    "color_disable",
    "color_select_off",
    "color_select_on",
};

static float s_replayHighlightQuad[12] __attribute__((aligned(16))) = {
    -1.0f,  1.0f, 0.0f,
     1.0f,  1.0f, 0.0f,
    -1.0f, -1.0f, 0.0f,
     1.0f, -1.0f, 0.0f,
};

int ReplayOption::cameraRow() const {
    return twoPlayer != 0;
}

int ReplayOption::firstShiftedRow() const {
    return twoPlayer ? 2 : 1;
}

int ReplayOption::secondShiftedRow() const {
    return twoPlayer ? 3 : 2;
}

int ReplayOption::thirdShiftedRow() const {
    return twoPlayer ? 4 : 3;
}

int ReplayOption::fourthShiftedRow() const {
    return twoPlayer ? 5 : 4;
}

int ReplayOption::screenRow() const {
    return 0;
}

int ReplayOption::lastRow() const {
    return twoPlayer ? 6 : 5;
}

ReplayOption::ReplayOption(int twoPlayer)
    : twoPlayer(twoPlayer), state(0), selectedRow(0), cameraMode(0),
      cameraTarget(0), displayItem(0), displayTarget(0), soundItem(0),
      screenLayout(0), cameras(0) {
    load();
}

ReplayOption::~ReplayOption() {
    root.clear();
}

int ReplayOption::load() {
    if (!twoPlayer) {
        if (!menu.loadPage("replay_panel1", "replay_option")) {
            return 0;
        }
    } else {
        if (!menu.loadPage("replay_panel2", "replay_option_2p")) {
            return 0;
        }
    }
    loadMenuLayer(this, reinterpret_cast<RaceMenuPage *>(&menu.resources), "defaultLayer");
    loadReplayOptionColors(this);
    createReplayOptionItems(this);
    return 1;
}

void loadReplayOptionColors(ReplayOption *option) {
    RaceMenuPageWave4 *page = &option->menu;
    gt2k_menu::MenuColor *colors = reinterpret_cast<gt2k_menu::MenuColor *>(option->colors);
    for (int i = 0; i < 5; ++i) {
        gt2k_menu::readResourceColor(&colors[i], &page->resources, s_replayOptionColorNames[i], 0);
    }
}

void createReplayOptionItems(ReplayOption *option) {
    RaceMenuPageWave4 *page = &option->menu;
    RaceMenuPage *resPage = reinterpret_cast<RaceMenuPage *>(&page->resources);
    for (int i = 0; i < 16; ++i) {
        option->items[i] =
            option->createItem(resPage, s_replayOptionItemNames[i], 1);
    }
    if (option->twoPlayer) {
        gt2k_game::SoundConfig *config = &gt2k_game::getGameStatus()->soundConfig;
        option->items[17] =
            option->createItem(resPage, s_replayOption2pItemNames[0], 1);
        option->items[18] =
            option->createItem(resPage, s_replayOption2pItemNames[config->reserved ? 1 : 2], 1);
    }
}

void ReplayOption::refresh() {
    int split = 0;
    ReplaySettings *settings = replaySettings();
    int mode = settings->cameraMode;
    int displayItems = settings->sound.replayOptions[0];
    int music = settings->sound.replayOptions[2];
    int soundEffects = settings->sound.replaySeEnabled;
    int target = settings->cameraTarget[mode];
    if (twoPlayer) {
        split = settings->sound.replayOptions[1];
    }
    CameraSlot *slot = reinterpret_cast<CameraSlotOwner *>(cameras)->slot(mode);
    if (selectedRow == cameraRow()) {
        highlightTarget = items[cameraMode];
    }
    int i;
    for (i = 0; i < 4; ++i) {
        setItemColor(i, split, mode == i);
    }
    int bit = 1;
    for (i = 0; i < 7; ++i) {
#if REPLAY_HAS_SPLIT_DISPLAY_LOCK
        setItemColor(i + 4, split && i == 1, (displayItems & bit) != 0);
#else
        setItemColor(i + 4, 0, (displayItems & bit) != 0);
#endif
        bit <<= 1;
    }
    if (selectedRow == secondShiftedRow()) {
        highlightTarget = items[displayItem + 4];
    }
    if (selectedRow == thirdShiftedRow()) {
        highlightTarget = items[displayTarget + 7];
    }
    if (selectedRow == firstShiftedRow()) {
        highlightTarget = items[cameraTarget + 11];
    }
    for (i = 0; i < 3; ++i) {
        int item = i + 11;
        int disabled = 0;
        if (((*(signed char *)slot >> i) & 1) == 0 || split) {
            disabled = 1;
        }
        setItemColor(item, disabled, target == i);
    }
    if (selectedRow == fourthShiftedRow()) {
        highlightTarget = items[soundItem + 14];
    }
    setItemColor(14, 0, music);
    setItemColor(15, 0, soundEffects);
    if (twoPlayer) {
        if (selectedRow == screenRow()) {
            highlightTarget = items[screenLayout ? 18 : 17];
        }
        setItemColor(17, 0, split == 0);
        setItemColor(18, 0, split);
    }
}

void ReplayOption::setItemColor(int item, int disabled, int selected) {
    const ReplayOptionColor *unselected = &colors[0];
    const ReplayOptionColor *color = &colors[2];
    if (!disabled) {
        color = &colors[1];
        if (!selected) {
            color = unselected;
        }
    }
    gt2k_menu::fillColors(reinterpret_cast<const gt2k_menu::MenuColor *>(color),
                          reinterpret_cast<gt2k_menu::ColorTarget *>(items[item]));
}

void ReplayOption::open() {
    ReplaySettings *settings = replaySettings();
    cameraMode = settings->cameraMode;
    if (cameraMode >= 4) {
        cameraMode = 0;
    }
    cameraTarget = settings->cameraTarget[cameraMode];
    if (twoPlayer) {
        screenLayout = settings->sound.replayOptions[1] != 0;
    } else {
        screenLayout = 0;
    }
    selectedRow = 0;
    highlight = 0.0f;
    state = 1;
    refresh();
}

void ReplayOption::close() {
    state = 0;
}

int ReplayOption::update(Control *control) {
    if (state == 0)
        return 0;

    int changed = 0;
    ReplaySettings *settings = replaySettings();
    unsigned confirm = control->pressed() & 0x40;
    int decide = confirm != 0;
    unsigned back = control->pressed() & 0x80;
    int cancel = back != 0;
    int up = control->repeat(1, 30, 3);
    int down = control->repeat(2, 30, 3);
    int left = control->repeat(4, 30, 3);
    int right = control->repeat(8, 30, 3);

    if (cancel) {
        playMenuSe(1);
        close();
        return 0;
    }

    if (selectedRow < lastRow() - 1 && down) {
        ++selectedRow;
        changed = 1;
    } else if (selectedRow > 0 && up) {
        --selectedRow;
        changed = 1;
    }

    // A split screen fixes the camera and its target, so their rows are passed over.
    if (twoPlayer && settings->sound.replayOptions[1]) {
        if (selectedRow == cameraRow())
            selectedRow = secondShiftedRow();
        if (selectedRow == firstShiftedRow())
            selectedRow = screenRow();
    }

    if (selectedRow == cameraRow()) {
        if (cameraMode > 0 && left) {
            --cameraMode;
            changed = 1;
        }
        if (cameraMode < 3 && right) {
            ++cameraMode;
            changed = 1;
        }
        if (decide) {
            ReplayCameraSlot *slot = replayCameraSlot(cameras, cameraMode);
            int target = settings->cameraTarget[cameraMode];
            if (!slot->allows(target))
                target = slot->defaultTarget;
            cameraTarget = target;
            setShotControls(cameras, reinterpret_cast<int>(organization), 0, cameraMode, target);
            if (slot->usesMusic)
                settings->sound.replayOptions[2] = 1;
            playMenuSe(7);
        }
    } else if (selectedRow == screenRow()) {
        if (screenLayout > 0 && left) {
            --screenLayout;
            changed = 1;
        }
        if (screenLayout < 1 && right) {
            ++screenLayout;
            changed = 1;
        }
        if (decide) {
            settings->sound.replayOptions[1] = screenLayout != 0;
            loadShotControls(cameras, reinterpret_cast<int>(organization), 0);
            playMenuSe(7);
        }
    } else if (selectedRow == secondShiftedRow() || selectedRow == thirdShiftedRow()) {
        int upperRow = selectedRow == secondShiftedRow();
#if REPLAY_HAS_SPLIT_DISPLAY_LOCK
        // The second item of the upper row is unavailable while the screen is split.
        int split = 0;
        if (twoPlayer)
            split = settings->sound.replayOptions[1] != 0;
#endif
        int index = upperRow ? displayItem : displayTarget;
        int count = upperRow ? 3 : 4;
        if (index > 0 && left) {
            --index;
            changed = 1;
        }
        if (index < count - 1 && right) {
            ++index;
#if REPLAY_HAS_SPLIT_DISPLAY_LOCK
            if (split && index == 1 && upperRow)
                index = 2;
#endif
            changed = 1;
        }
#if REPLAY_HAS_SPLIT_DISPLAY_LOCK
        if (split && index == 1)
            index = upperRow ? 0 : index;
#endif
        if (upperRow) {
            displayItem = index;
            displayTarget = displayTarget == 3 && index == 2 ? 3 : index;
        } else {
            displayTarget = index;
            displayItem = index < 3 ? index : 2;
        }
        int item = upperRow ? displayItem : displayTarget + 3;
        int bit = 1 << item;
        if (decide) {
            settings->sound.replayOptions[0] ^= bit;
            playMenuSe(7);
        }
    } else if (selectedRow == firstShiftedRow()) {
        int mode = settings->cameraMode;
        ReplayCameraSlot *slot = replayCameraSlot(cameras, mode);
        int fallback = slot->defaultTarget;
        if (!slot->allows(cameraTarget)) {
            cameraTarget = fallback;
            setShotControls(cameras, reinterpret_cast<int>(organization), 0, mode, fallback);
        }
        int previous = cameraTarget;
        if (left) {
            while (cameraTarget-- > 0) {
                if (slot->allows(cameraTarget)) {
                    changed = 1;
                    break;
                }
            }
            if (cameraTarget < 0)
                cameraTarget = previous;
        }
        if (right) {
            while (cameraTarget++ < 2) {
                if (slot->allows(cameraTarget)) {
                    changed = 1;
                    break;
                }
            }
            if (cameraTarget >= 3)
                cameraTarget = previous;
        }
        if (decide) {
            if (slot->allows(cameraTarget))
                setShotControls(cameras, reinterpret_cast<int>(organization), 0, mode, cameraTarget);
            playMenuSe(7);
        }
    } else if (selectedRow == fourthShiftedRow()) {
        int preset = reinterpret_cast<ShotBank *>(cameras)->ranges[0].start();
        int musicLocked = replayCameraSlot(cameras, preset)->usesMusic != 0;
        if (soundItem > 0 && left) {
            --soundItem;
            changed = 1;
        }
        if (soundItem < 1 && right) {
            ++soundItem;
            changed = 1;
        }
        if (musicLocked)
            soundItem = 1;
        if (decide) {
            if (soundItem == 0)
                settings->sound.replayOptions[2] = settings->sound.replayOptions[2] != 1;
            else
                settings->sound.replaySeEnabled = settings->sound.replaySeEnabled != 1;
            playMenuSe(7);
        }
    }

    if (changed) {
        resetHighlight();
        playMenuSe(3);
    }
    refresh();
    stepHighlight();
    root.onUpdate();
    return 1;
}

void ReplayOption::draw(Surface *surface) {
    if (state) {
        beginRaceMenu(surface);
        drawLayer(1);
        drawReplayOptionHighlight(this);
        endRaceMenu();
    }
}

void ReplayOption::resetHighlight() {
    highlight = 0.5f;
}

void ReplayOption::stepHighlight() {
    highlight -= 1.0f / VideoFrameRate;
    if (highlight < 0.0f)
        highlight = 0.5f;
}

void drawReplayOptionHighlight(ReplayOption *option) {
    if (!option->highlightTarget)
        return;
    pglAlphaFunc(72, 1.0f);
    pglColor4f(1.0f, 1.0f, 1.0f, option->highlight);
    pglPushMatrix();
    gt2k_menu::Transitive *target = option->highlightTarget;
    translateModel(target->m_posX.getPosition(), target->m_posY.getPosition(), 0.0f);
    gt2k_menu::Transitive *target2 = option->highlightTarget;
    scaleModel(target2->m_scaleX * 0.5f, target2->m_scaleY * 0.5f, 1.0f);
    submitHudStrip(s_replayHighlightQuad, 0, 0, 0, 4);
    pglPopMatrix();
}

void ReplayOption::setReplay(RaceOrganization *organization, CameraDirectorStorage *cameras) {
    this->organization = organization;
    this->cameras = cameras;
}

int ReplayOption::isOpen() const {
    return state;
}

__asm__(".comm __ti12ReplayOption,12,8");

extern "C" {
void *raceMenuLayerTypeFn(void) __asm__("__tf13RaceMenuLayer");
extern int __ti13RaceMenuLayer[2];
extern int __ti12ReplayOption[3];
void slot___tf12ReplayOption() __asm__("__tf12ReplayOption");
void slot__$_12ReplayOption() __asm__("_$_12ReplayOption");
}

extern const VirtualSlot replayOptionDispatch[] __asm__("_vt$12ReplayOption");
const VirtualSlot replayOptionDispatch[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tf12ReplayOption),
    VIRTUAL_SLOT(_$_12ReplayOption),
};

extern "C" {
void *replayOptionTypeFn(void) __asm__("__tf12ReplayOption");
void *replayOptionTypeFn(void) {
    if (!__ti12ReplayOption[0]) {
        raceMenuLayerTypeFn();
        __rtti_si(__ti12ReplayOption, "12ReplayOption", __ti13RaceMenuLayer);
    }
    return __ti12ReplayOption;
}
}
