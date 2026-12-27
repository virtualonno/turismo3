#ifndef INCLUDE_GAME_RACEMENULAYER_H
#define INCLUDE_GAME_RACEMENULAYER_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#include "core/menu/object.h"
struct RaceMenuPage;
class Surface;

struct RaceMenuLayer {
    gt2k_menu::Transitive *layer;
    gt2k_menu::RootObject root;
    int enabled;

    virtual ~RaceMenuLayer();
    RaceMenuLayer();
    gt2k_menu::Item *createItem(RaceMenuPage *, const char *, int);
    gt2k_menu::Item *attachItem(gt2k_menu::Item *, int);
    void removeItem(gt2k_menu::Transitive *);
    gt2k_menu::Transitive *getLayer();
    const gt2k_menu::Transitive *getLayer() const;
    void load(RaceMenuPage *, const char *);
    void updateLayer();
    void resetLayer();
    void clearLayer();
    void broadcastEvent(void *msg);
    void drawLayer(int sorted);
    void renderLayer(Surface *surface, int sorted);
    void setVisible(gt2k_menu::Transitive *item, bool visible);
    int isEnabled() const;
    void setEnabled(int value);
};
#else
struct RaceMenuLayer {
    void *layer;
    u32 root[9];
    int enabled;
    struct RaceMenuLayer_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACEMENULAYER_H */
