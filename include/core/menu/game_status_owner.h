#ifndef CORE_MENU_GAME_STATUS_OWNER_H
#define CORE_MENU_GAME_STATUS_OWNER_H

namespace gt2k_game {

class GameStatus {
public:
    virtual void initialize();
    virtual ~GameStatus();
};

class GameStatusOwner {
    int state;
    GameStatus *status;

public:
    GameStatusOwner();
    void clear();
    GameStatus *get() const;
};

struct GameStatusAlloc;

struct GameStatusHolder {
    int state;
    GameStatusAlloc *status;

    void ensureStatus();
};

GameStatusOwner *getGameStatusOwner();

} // namespace gt2k_game

#endif
