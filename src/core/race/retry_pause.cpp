#include <new>
#include "core/menu/operator_base.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/retry_pause.h"
#include "core/race/race_event_ids.h"
#include "race_organization.h"

PauseMenuWithRetry::PauseMenuWithRetry() {
    page.loadPage("pause3", "pause_retry");
    RaceMenuPage *p = reinterpret_cast<RaceMenuPage *>(&page.resources);
    loadWindow(p, "defaultLayer", 0);
    gt2k_menu::Transitive *root = layer;
    buttons[0].init(p, root, "m_continue", PauseContinue);
    buttons[1].init(p, root, "m_exit", PauseStay);
    buttons[2].init(p, root, "m_retry", PauseRetry);
    buttons[3].init(p, root, "m_ok", PauseExit);
    buttons[4].init(p, root, "m_cancel", PauseStay);
    label = createItem(p, "exit_message", 1);
    showMain();
    enabled = 1;
}

void PauseMenuWithRetry::showMain() {
    confirming = false;
    buttons[0].setVisible(true);
    buttons[1].setVisible(true);
    buttons[2].setVisible(true);
    buttons[3].setVisible(false);
    buttons[4].setVisible(false);
    setVisible(label, false);
    group[0] = &buttons[0];
    group[1] = &buttons[1];
    group[2] = &buttons[2];
    activeList = group;
    activeCount = 3;
    cursor = 0;
}

void PauseMenuWithRetry::showConfirm() {
    confirming = true;
    buttons[0].setVisible(false);
    buttons[1].setVisible(false);
    buttons[2].setVisible(false);
    buttons[3].setVisible(true);
    buttons[4].setVisible(true);
    setVisible(label, true);
    group[0] = &buttons[3];
    group[1] = &buttons[4];
    activeList = group;
    activeCount = 2;
    cursor = 1;
}

void PauseMenuWithRetry::toggleMode() {
    if (confirming)
        showMain();
    else
        showConfirm();
}

void PauseMenuWithRetry::setIconState(bool state) {
    buttons[2].setEnabled(state);
}

RacePauseWithRetry::RacePauseWithRetry() {
    reset();
}

RacePauseWithRetry::~RacePauseWithRetry() {}

void RacePauseWithRetry::reset() {
    menu.setIconState(true);
    menu.showMain();
    restartTimeout();
    result = 0;
}

int RacePauseWithRetry::update(Control *control, RaceOrganization *organization) {
    if (!result) {
        result = 1;
        menu.showMain();
    }
    PauseMenuWithRetry *m = &menu;
    // Taking this event leaves the Retry button unselectable.
    if (organization && organization->takeEvent(raceRetryDisabledEvent)) {
        m->setIconState(false);
    }
    STEP_PAUSE_SELECTION(m, control);
}

void RacePauseWithRetry::draw(Surface *surface) {
    menu.renderLayer(surface, 1);
}
