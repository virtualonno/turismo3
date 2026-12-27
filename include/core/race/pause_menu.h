#ifndef GT3_CORE_RACE_PAUSE_MENU_H
#define GT3_CORE_RACE_PAUSE_MENU_H

#include "core/race/race_menu_page.h"
#include "game/PauseBase.h"
#include "game/RaceMenuWindow.h"
#include "game/ReplayOption.h"

struct RaceMenuButtonState {
    bool active;
    int id;
    bool visible;
    bool enabled;

    RaceMenuButtonState() : active(false), id(0), visible(true), enabled(true) {}
    virtual void tick();
    virtual void apply();

    // A change shows on the button's icons at once.
    void setVisible(bool value) {
        visible = value;
        apply();
    }
    void setEnabled(bool value) {
        enabled = value;
        apply();
    }
};

struct RaceMenuImageBlinkButtonState : public RaceMenuButtonState {
    gt2k_menu::Item *normalItem;
    gt2k_menu::Item *selectedItem;
    float blink;

    void init(RaceMenuPage *page, gt2k_menu::Transitive *parent, const char *name, int id);
    virtual void tick();
    virtual void apply();
};

struct RaceMenuSelectWindow : public RaceMenuWindow {
    RaceMenuButtonState **activeList;
    int activeCount;
    int cursor;
    int confirmed;
    int cancelled;
    int anyInput;
    int playsSounds;

    RaceMenuSelectWindow() {
        anchor = 0;
        activeList = 0;
        activeCount = 0;
        cursor = 0;
        confirmed = 0;
        cancelled = 0;
        anyInput = 0;
        playsSounds = 1;
    }

    void update(Control *control);
};

#define STEP_PAUSE_SELECTION(m, control) \
    m->update(control); \
    if (m->confirmed) { \
        restartTimeout(); \
        int id = m->activeList[m->cursor]->id; \
        if (id == PauseStay) { \
            m->toggleMode(); \
        } else { \
            result = 0; \
            return id; \
        } \
    } \
    if (m->cancelled) { \
        restartTimeout(); \
        if (!m->confirming) { \
            result = 0; \
            return PauseContinue; \
        } \
        m->showMain(); \
    } \
    if (!m->anyInput) { \
        if (tickTimeout()) { \
            result = 0; \
            return PauseTimedOut; \
        } \
        return PauseNone; \
    } \
    restartTimeout(); \
    return PauseStay

#endif
