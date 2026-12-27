#ifndef GT3_CORE_MENU_ARCADE_ARGS_H
#define GT3_CORE_MENU_ARCADE_ARGS_H

namespace gt2k_menu {

/* What the arcade menu hands to the race it starts. */
struct ArcadeArgs {
    int mode, course, raceCode, color, firstColor, firstHandling, firstAutomatic, opponent;
    int options, type, race, secondColor, secondHandling, secondAutomatic, flags;

    ArcadeArgs() : mode(0), course(0), raceCode(0), color(0), firstColor(0), firstHandling(0), firstAutomatic(0),
        opponent(0), options(0), type(0), race(0), secondColor(0), secondHandling(0), secondAutomatic(0), flags(0) {}

    void clear() {
        mode = 0;
        course = 0;
        raceCode = 0;
        color = 0;
        firstColor = 0;
        firstHandling = 0;
        firstAutomatic = 0;
        opponent = 0;
        options = 0;
        type = 0;
        race = 0;
        secondColor = 0;
        secondHandling = 0;
        secondAutomatic = 0;
        flags = 0;
    }
};

} // namespace gt2k_menu

#endif
