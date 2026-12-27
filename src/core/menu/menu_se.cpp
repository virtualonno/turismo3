#include "core/menu/menu_se.h"
#include "core/menu/records_menu_arg.h"

extern "C" void playMusicTrack(int group, int track, int mode, float gain);
namespace gameAudio {
void playTrack(int track, int previous, float gain, int mode);
}

namespace gt2k_menu {

static inline gt2k_game::SoundConfig *getSoundConfig(gt2k_game::GameStatusRecordsView *status) {
    return &status->soundConfig;
}

void playMenuSe(int group, int track, int mode) {
    if (getSoundConfig(gt2k_game::getGameStatus())->menuSeEnabled != 0) {
        playMusicTrack(group, track, mode, 0.8f);
    }
}

void playMenuSeEx(int track, int previous, int mode) {
    if (getSoundConfig(gt2k_game::getGameStatus())->menuSeEnabled != 0) {
        gameAudio::playTrack(track, previous, 0.8f, mode);
    }
}

} // namespace gt2k_menu
