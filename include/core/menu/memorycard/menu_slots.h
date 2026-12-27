#ifndef GT3_CORE_MENU_MEMORYCARD_MENU_SLOTS_H
#define GT3_CORE_MENU_MEMORYCARD_MENU_SLOTS_H

#include "core/system/rtti_runtime.h"
#include "core/system/virtual_slot.h"

extern "C" {
void slot___lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell()
    __asm__("__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot___ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell()
    __asm__("__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot_pollAction() __asm__("pollAction");
void slot_isSelectable__CQ29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl()
    __asm__("isSelectable__CQ29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl");
void slot_updateActionItem__FP14ActionMenuItemPvi()
    __asm__("updateActionItem__FP14ActionMenuItemPvi");
void slot_leave__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControli()
    __asm__("leave__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControli");
void slot_activate__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControl()
    __asm__("activate__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControl");
void slot_pollCardMenuItem() __asm__("pollCardMenuItem");
void slot_memorycardLayerMenuItemNoop() __asm__("memorycardLayerMenuItemNoop");
void slot_memorycardLayerMenuItemDefaultFlag__Fv()
    __asm__("memorycardLayerMenuItemDefaultFlag__Fv");
void slot_enterLayerMenu() __asm__("enterLayerMenu");
void slot_update__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControl()
    __asm__("update__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControl");
void slot_leave__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli()
    __asm__("leave__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli");
void slot_sort__Q29gt2k_menu5pListPFPCvPCv_i()
    __asm__("sort__Q29gt2k_menu5pListPFPCvPCv_i");
void slot___pure_virtual() __asm__("__pure_virtual");

extern int rtti_ti_MemorycardLayerMenu[4] __asm__("__tiQ29gt2k_menu19MemorycardLayerMenu");
void *rtti_tf_MemorycardLayerMenu() __asm__("__tfQ29gt2k_menu19MemorycardLayerMenu");

extern int rtti_ti_MemorycardMenuItemItem[3] __asm__("__tiQ29gt2k_menu22MemorycardMenuItemItem");
void *rtti_tf_MemorycardMenuItemItem() __asm__("__tfQ29gt2k_menu22MemorycardMenuItemItem");

extern int rtti_ti_MemorycardLayerMenuItem[3] __asm__("__tiQ29gt2k_menu23MemorycardLayerMenuItem");
void *rtti_tf_MemorycardLayerMenuItem() __asm__("__tfQ29gt2k_menu23MemorycardLayerMenuItem");

void initMcMenuB__9gt2k_menuPv(void *);
void setMenuOption__Q29gt2k_menu15MenuOptionGroupii(void *, int, int);
}

void playMenuSe(int id);

namespace gt2k_menu {
void initMcMenuB(void *ptr);
}

#endif
