#ifndef CORE_GARAGE_AWARD_LIST_H
#define CORE_GARAGE_AWARD_LIST_H

// The awards that an event unlocks, at most one per group.
struct AwardList {
    int count;
    const char *keys[6];
    signed char reasons[6];

    int size() const __asm__("awardListSize__FUi");
    const char *key(int index) const __asm__("awardListKey__FUiUi");
    signed char reason(int index) const __asm__("awardListReason__FUiUi");
};

extern "C" AwardList *collectAwards(AwardList *list, const char *code, int place);
int isAwardReason(signed char reason) __asm__("isValidAwardReason__FUl");

#endif
