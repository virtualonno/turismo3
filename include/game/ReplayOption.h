#ifndef INCLUDE_GAME_REPLAYOPTION_H
#define INCLUDE_GAME_REPLAYOPTION_H

#include "core/race/race_menu_page.h"
#ifdef __GNUG__
#pragma interface
#endif

struct CameraDirectorStorage;
class RaceOrganization;
struct Control;

struct ReplayOptionColor {
    float r, g, b, a;

    ReplayOptionColor() {
        r = 0.502f;
        g = 0.502f;
        b = 0.502f;
        a = 0.502f;
    }
};

struct ReplayOption : public RaceMenuLayer {
    int twoPlayer;
    RaceMenuPageWave4 menu;
    int state;
    int selectedRow;
    int cameraMode;
    int cameraTarget;
    int displayItem;
    int displayTarget;
    int soundItem;
    int screenLayout;
    float highlight;
    ReplayOptionColor colors[5];
    gt2k_menu::Item *items[19];
    gt2k_menu::Item *highlightTarget;
    RaceOrganization *organization;
    CameraDirectorStorage *cameras;

    ReplayOption(int twoPlayer);
    ~ReplayOption();
    int load();
    void open();
    void close();
    int isOpen() const;
    int update(Control *control);
    void draw(Surface *surface);
    void refresh();
    void setItemColor(int item, int disabled, int selected);

    int cameraRow() const;
    int screenRow() const;
    int firstShiftedRow() const;
    int secondShiftedRow() const;
    int thirdShiftedRow() const;
    int fourthShiftedRow() const;
    int lastRow() const;
    void resetHighlight();
    void stepHighlight();
    void setReplay(RaceOrganization *organization, CameraDirectorStorage *cameras);
    void setTarget(RaceOrganization *organization, CameraDirectorStorage *cameras) {
        this->organization = organization;
        this->cameras = cameras;
    }
};

#endif /* INCLUDE_GAME_REPLAYOPTION_H */
