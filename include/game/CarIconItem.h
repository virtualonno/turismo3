#ifndef INCLUDE_GAME_CARICONITEM_H
#define INCLUDE_GAME_CARICONITEM_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#include "core/menu/object.h"
struct ResultIcon;
#if defined(__GNUG__) && !defined(GT3_RESULT_PANEL_OWNER)
#pragma interface
#endif
struct CarIconItem : gt2k_menu::Item {
    CarIconItem(const char *, const void *);
#ifdef GT3_RESULT_PANEL_OWNER
    virtual void onDraw() __asm__("onDraw__Q29gt2k_menu15CarIconItemView");
    void setIcon(ResultIcon *p) __asm__("setResultBarOwner__FUiUi");
#endif
    ResultIcon *icon;
};
#else
struct CarIconItem {
    unsigned char item[256];
    void *icon;
};
#endif

#endif /* INCLUDE_GAME_CARICONITEM_H */
