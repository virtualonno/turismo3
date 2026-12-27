#ifndef CORE_REWARDS_PRIZE_ITEMS_H
#define CORE_REWARDS_PRIZE_ITEMS_H

// Items the prize pages create by name. Each reads what it shows from the control that owns the page.

unsigned int findPageItemResourceTexture(unsigned int resources, unsigned int def);

namespace gt2k_menu {

class Item;
struct ItemDef;
class PageResources;
class PrizeControlBase;
class MiniPrizeControlBase;
class GTmodeTrophyControl;
class ConsolationControl;
class TrophyGetControl;

// The texture an item's record names, or 0.
static inline int itemTexture(const PageResources *resources, const ItemDef *def) {
    return findPageItemResourceTexture(reinterpret_cast<unsigned int>(resources), reinterpret_cast<unsigned int>(def));
}

Item *createRankItem(MiniPrizeControlBase *control, const PageResources *resources, int, const ItemDef *def);
Item *createPrizeMoneyItem(MiniPrizeControlBase *control, const PageResources *resources, int, const ItemDef *def);
Item *createBonusMoneyItem(TrophyGetControl *control, const PageResources *resources, int, const ItemDef *def);

// The credits as they count up, their shadow, and what is left of the prize.
Item *createGtmodeCounterItem(GTmodeTrophyControl *control, const PageResources *resources, int, const ItemDef *def);
Item *createConsolationCounterItem(ConsolationControl *control, const PageResources *resources, int, const ItemDef *def);
Item *createTrophyCounterItem(TrophyGetControl *control, const PageResources *resources, int, const ItemDef *def);
Item *createGtmodeShadowItem(GTmodeTrophyControl *control, const PageResources *resources, int, const ItemDef *def);
Item *createConsolationShadowItem(ConsolationControl *control, const PageResources *resources, int, const ItemDef *def);
Item *createTrophyShadowItem(TrophyGetControl *control, const PageResources *resources, int, const ItemDef *def);
Item *createTrophyRemainItem(TrophyGetControl *control, const PageResources *resources, int, const ItemDef *def);
Item *createGtmodeRemainItem(GTmodeTrophyControl *control, const PageResources *resources, int, const ItemDef *def);
Item *createConsolationRemainItem(ConsolationControl *control, const PageResources *resources, int, const ItemDef *def);

// The trophy of each page.
Item *createLicenseTrophyItem(PrizeControlBase *control, const PageResources *resources, int, const ItemDef *def);
Item *createPlainTrophyItem(PrizeControlBase *control, const PageResources *resources, int, const ItemDef *def);
Item *createArcadeTrophyItem(MiniPrizeControlBase *control, const PageResources *resources, int, const ItemDef *def);
Item *createGtmodeTrophyItem(MiniPrizeControlBase *control, const PageResources *resources, int, const ItemDef *def);
Item *createConsolationTrophyItem(MiniPrizeControlBase *control, const PageResources *resources, int, const ItemDef *def);
Item *createChampionShipTrophyItem(PrizeControlBase *control, const PageResources *resources, int, const ItemDef *def);

} // namespace gt2k_menu

#endif
