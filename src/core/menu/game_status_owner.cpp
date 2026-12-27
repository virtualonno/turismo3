#include "core/menu/game_status_owner.h"

namespace gt2k_game {

struct GameStatusAlloc {
    unsigned char data[0x35210];
    GameStatusAlloc() __asm__("__Q29gt2k_game13GameStatusObj");
    void init() __asm__("init__Q29gt2k_game13GameStatusObj");
};

GameStatusOwner::GameStatusOwner() : state(0), status(0) {}

void GameStatusOwner::clear() {
    state = 0;
    if (status) {
        delete status;
        status = 0;
    }
}

void GameStatusHolder::ensureStatus() {
    if (status == 0) {
        status = new GameStatusAlloc();
        status->init();
    }
}

GameStatus *GameStatusOwner::get() const {
    return status;
}

GameStatusOwner gameStatusOwner;

GameStatusOwner *getGameStatusOwner() {
    return &gameStatusOwner;
}

} // namespace gt2k_game
