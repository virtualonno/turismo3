#ifndef CORE_REWARDS_RACE_PRIZE_H
#define CORE_REWARDS_RACE_PRIZE_H

namespace gt2k_menu {

// A race's prize category, numbered like the prefixes of its trophy models:
// a_easy_ to a_special_ in arcade mode, g_easy_ to g_special_ in GT mode.
enum PrizeCategory {
    PRIZE_ARCADE_EASY = 1,
    PRIZE_ARCADE_NORMAL,
    PRIZE_ARCADE_HARD,
    PRIZE_ARCADE_SPECIAL,
    PRIZE_GTMODE_EASY,
    PRIZE_GTMODE_NORMAL,
    PRIZE_GTMODE_HARD,
    PRIZE_GTMODE_SPECIAL
};

enum PrizePlace { PRIZE_GOLD, PRIZE_SILVER, PRIZE_BRONZE };

static inline bool isPodium(int place) { return place >= PRIZE_GOLD && place <= PRIZE_BRONZE; }

// The trophies the player has won at least once. Arcade mode only counts gold.
enum PodiumFlag {
    PODIUM_GTMODE_EASY_GOLD = 0x1,
    PODIUM_GTMODE_EASY_SILVER = 0x2,
    PODIUM_GTMODE_EASY_BRONZE = 0x4,
    PODIUM_GTMODE_NORMAL_GOLD = 0x8,
    PODIUM_GTMODE_NORMAL_SILVER = 0x10,
    PODIUM_GTMODE_NORMAL_BRONZE = 0x20,
    PODIUM_GTMODE_HARD_GOLD = 0x40,
    PODIUM_GTMODE_HARD_SILVER = 0x80,
    PODIUM_GTMODE_HARD_BRONZE = 0x100,
    PODIUM_GTMODE_SPECIAL_GOLD = 0x200,
    PODIUM_GTMODE_SPECIAL_SILVER = 0x400,
    PODIUM_GTMODE_SPECIAL_BRONZE = 0x800,
    PODIUM_ARCADE_EASY_GOLD = 0x1000,
    PODIUM_ARCADE_NORMAL_GOLD = 0x2000,
    PODIUM_ARCADE_HARD_GOLD = 0x4000,
    PODIUM_ARCADE_SPECIAL_GOLD = 0x8000,
    PODIUM_CONSOLATION = 0x10000
};

// The license and championship trophies the player has been given, numbered like their models:
// lic_b to lic_d, then champ_00 to champ_09.
enum TrophyFlag {
    TROPHY_LICENSE_B = 0x1,
    TROPHY_LICENSE_A = 0x2,
    TROPHY_LICENSE_IB = 0x4,
    TROPHY_LICENSE_IA = 0x8,
    TROPHY_LICENSE_S = 0x10,
    TROPHY_LICENSE_D = 0x20,
    TROPHY_CHAMPIONSHIP_0 = 0x40,
    TROPHY_CHAMPIONSHIP_1 = 0x80,
    TROPHY_CHAMPIONSHIP_2 = 0x100,
    TROPHY_CHAMPIONSHIP_3 = 0x200,
    TROPHY_CHAMPIONSHIP_4 = 0x400,
    TROPHY_CHAMPIONSHIP_5 = 0x800,
    TROPHY_CHAMPIONSHIP_6 = 0x1000,
    TROPHY_CHAMPIONSHIP_7 = 0x2000,
    TROPHY_CHAMPIONSHIP_8 = 0x4000,
    TROPHY_CHAMPIONSHIP_9 = 0x8000
};

} // namespace gt2k_menu

#endif
