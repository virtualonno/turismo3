#ifndef CORE_HUD_BACK_PANEL_H
#define CORE_HUD_BACK_PANEL_H

struct HudTexEnv;
struct HudTextureSlot {
    void *table;
    HudTexEnv *texture;
};

struct HudBackPanel : HudTextureSlot {
    short x, y, width, height;
    unsigned char alignX, alignY;
    unsigned char padding[6];
    int panel;
};

void chooseBackPanel(HudBackPanel *object, int panel);

#endif
