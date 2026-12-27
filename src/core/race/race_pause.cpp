#include <new>
#include "core/menu/operator_base.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"

PauseMenu::PauseMenu() {
    page.loadPage("pause1", "pause_race");
    RaceMenuPage *p = reinterpret_cast<RaceMenuPage *>(&page.resources);
    loadWindow(p, "defaultLayer", 0);
    gt2k_menu::Transitive *root = layer;
    buttons[0].init(p, root, "m_continue", PauseContinue);
    buttons[1].init(p, root, "m_exit", PauseStay);
    buttons[2].init(p, root, "m_ok", PauseExit);
    buttons[3].init(p, root, "m_cancel", PauseStay);
    label = createItem(p, "exit_message", 1);
    showMain();
    enabled = 1;
}

void PauseMenu::showMain() {
    confirming = false;
    buttons[0].setVisible(true);
    buttons[1].setVisible(true);
    buttons[2].setVisible(false);
    buttons[3].setVisible(false);
    setVisible(label, false);
    enabled = 1;
    group[0] = &buttons[0];
    group[1] = &buttons[1];
    activeList = group;
    activeCount = 2;
    cursor = 0;
}

void PauseMenu::showConfirm() {
    confirming = true;
    buttons[0].setVisible(false);
    buttons[1].setVisible(false);
    buttons[2].setVisible(true);
    buttons[3].setVisible(true);
    setVisible(label, true);
    group[0] = &buttons[2];
    group[1] = &buttons[3];
    activeList = group;
    activeCount = 2;
    cursor = 1;
    enabled = 1;
}

void PauseMenu::toggleMode() {
    if (confirming)
        showMain();
    else
        showConfirm();
}

RacePause::RacePause() {
    reset();
}

RacePause::~RacePause() {}

void RacePause::reset() {
    menu.showMain();
    restartTimeout();
    result = 0;
}

int RacePause::update(Control *control, RaceOrganization *organization) {
    if (!result) {
        result = 1;
        menu.showMain();
    }
    PauseMenu *m = &menu;
    STEP_PAUSE_SELECTION(m, control);
}

void RacePause::draw(Surface *surface) {
    menu.renderLayer(surface, 1);
}
