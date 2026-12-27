#include "core/menu/menu_bgm_state.h"
#include "core/menu/records_menu_arg.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"

extern int garageNamesMatch(const char *a, const char *b);
extern int stringHasPrefix(const char *prefix, const char *text);
extern void setVoiceLevel(void *voice, float gain, int pan, int channel);

namespace gameAudio {
void stopPlayback();
}

namespace gt2k_menu {
extern void playMenuSe(int group, int track, int mode);
}

MenuBgmState::MenuBgmState() : lastId(NoMenuBgm) {}

int MenuBgmState::updatePageBgm(const char *path) {
    int bgm = NoMenuBgm;
    do {
        if (stringHasPrefix("cd/", path)) {
            bgm = 2;
            break;
        }
        if (garageNamesMatch("00cmn/cd_ride_sure", path)) {
            bgm = 2;
            break;
        }
        if (stringHasPrefix("at/", path)) {
            bgm = 16;
            break;
        }
        if (garageNamesMatch("00cmn/ws_fit_sure", path)) {
            bgm = 16;
            break;
        }
        if (stringHasPrefix("hm/", path)) {
            bgm = 6;
        }
        if (stringHasPrefix("lc/", path)) {
            bgm = 7;
            break;
        }
        if (stringHasPrefix("r/", path)) {
            bgm = 4;
            break;
        }
        if (stringHasPrefix("replay_theater", path)) {
            bgm = 26;
            break;
        }
        if (garageNamesMatch("00cmn/race_info", path)) {
            bgm = 4;
            break;
        }
        if (stringHasPrefix("ts/", path)) {
            bgm = 15;
            break;
        }
        if (stringHasPrefix("map", path)) {
            bgm = 5;
            break;
        }
        if (stringHasPrefix("mt/", path)) {
            bgm = 9;
            break;
        }
        if (stringHasPrefix("ar/", path)) {
            bgm = 0;
            break;
        }
    } while (0);
    if (lastId != bgm) {
        if (bgm == NoMenuBgm) {
            gameAudio::stopPlayback();
        } else {
            gt2k_menu::playMenuSe(bgm, 0, 1);
        }
        lastId = bgm;
    }
    return 1;
}

void playMenuSe(int soundId) {
    const gt2k_game::SoundConfig *sound = &gt2k_game::getGameStatus()->soundConfig;
    if (sound->settings[0]) {
        setVoiceLevel((void *)soundId, 1.0f, 64, -1);
    }
}
