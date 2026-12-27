#include <new>
#include "core/menu/operator_base.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/replay_pause.h"
#include "game/RaceBase.h"
#include "race_organization.h"

ReplayPauseMenu::ReplayPauseMenu() {
    page.loadPage("pause2", "pause_replay");
    RaceMenuPage *p = reinterpret_cast<RaceMenuPage *>(&page.resources);
    loadWindow(p, "defaultLayer", 0);
    gt2k_menu::Transitive *root = layer;
    buttons[0].init(p, root, "m_continue", PauseContinue);
    buttons[1].init(p, root, "m_exit", PauseExit);
    buttons[2].init(p, root, "m_replay", PauseStay);
    group[0] = &buttons[0];
    group[1] = &buttons[1];
    group[2] = &buttons[2];
    activeList = group;
    activeCount = 3;
    enabled = 1;
}

ReplayPause::ReplayPause(void *twoPlayer) : view(reinterpret_cast<int>(twoPlayer)) {
    reset();
}

ReplayPause::~ReplayPause() {}

void ReplayPause::reset() {
    menu.cursor = 0;
    restartTimeout();
}

void ReplayPause::attach(RaceOrganization *organization) {
    CameraDirectorStorage *cameras = organization->currentRace()->cameras();
    view.setTarget(organization, cameras);
}

int ReplayPause::update(Control *control, RaceOrganization *organization) {
    ReplayOption *v = &view;
    if (v->state != 0) {
        v->update(control);
        return PauseStay;
    }
    RaceMenuSelectWindow *m = &menu;
    m->update(control);
    if (m->confirmed) {
        restartTimeout();
        if (m->cursor == 2) {
            v->open();
        }
        return m->activeList[m->cursor]->id;
    } else if (m->cancelled) {
        restartTimeout();
        return PauseContinue;
    } else if (!m->anyInput) {
        return tickTimeout() ? PauseTimedOut : PauseNone;
    }
    restartTimeout();
    return PauseStay;
}

void ReplayPause::draw(Surface *surface) {
    ReplayOption *v = &view;
    if (v->state == 0) {
        menu.renderLayer(surface, 1);
    } else {
        v->draw(surface);
    }
}
