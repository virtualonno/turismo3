#ifndef CORE_GARAGE_RACE_CATEGORY_H
#define CORE_GARAGE_RACE_CATEGORY_H

/* The kind of event a race code names. Categories 5 to 8 all print as championships;
   the code's first letter, G, E or D, tells them apart. */
enum RaceCategory {
    RACE_CATEGORY_NONE = 0,
    RACE_CATEGORY_ARCADE, RACE_CATEGORY_TWO_PLAYER,
    RACE_CATEGORY_TIME_TRIAL, RACE_CATEGORY_FREE_RUN,
    RACE_CATEGORY_CHAMPIONSHIP, RACE_CATEGORY_CHAMPIONSHIP_ROUND,
    RACE_CATEGORY_CHAMPIONSHIP_E, RACE_CATEGORY_CHAMPIONSHIP_D,
    RACE_CATEGORY_LICENSE_B = 9, RACE_CATEGORY_LICENSE_A, RACE_CATEGORY_LICENSE_IB,
    RACE_CATEGORY_LICENSE_IA, RACE_CATEGORY_LICENSE_S, RACE_CATEGORY_LICENSE_R,
    RACE_CATEGORY_TEST_400, RACE_CATEGORY_TEST_1000, RACE_CATEGORY_TEST_MAX,
    RACE_CATEGORY_LAST = 17
};

/* Splits a race code into its category and, where the code carries one, its number;
   the number is -1 otherwise. */
void parseRaceCode(const char *code, RaceCategory *category, int *index);

#endif
