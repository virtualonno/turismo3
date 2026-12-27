#ifndef CORE_HUD_MINI_PRIZE_H
#define CORE_HUD_MINI_PRIZE_H

#include "core/graphics/prize_model.h"

struct PrizeKey {
    int category;
    int index;

    PrizeKey() : category(-1), index(-1) {}
    PrizeKey(int category, int index) : category(category), index(index) {}
    bool operator==(const PrizeKey &other) const {
        return category == other.category && index == other.index;
    }
};

class MiniPrize : public PrizeBase {
    PrizeKey current;

public:
    MiniPrize();
    virtual ~MiniPrize();
    virtual void release() __asm__("reset__9MiniPrize");
    virtual void drawMiniPrize(void *arg) __asm__("draw__13MiniPrizeDrawPv");
    void load(const PrizeKey *key, int a, int b, int c);
    void setPrize(const PrizeKey *key, int style, int active, int a, int b, int c);
    void presentActive();
    void present(PrizeModelSetContext *prize);
    void advance(PrizeModelSetContext *target);
    const char *gradeName() const;
    PrizeModelSetContext *prizeData();
    const PrizeModelSetContext *prizeData() const;
};

/* Writes the path of a prize's model file. */
void buildPrizeData(char *buffer, const PrizeKey *key);
/* Loads a model file, into memory of the given size if there is any. A borrowed model is
   not freed with the prize. */
void loadPrizeData(MiniPrize *prize, const char *path, int memory, int size, int borrowed);
/* The name of a license grade: 0 gold, 1 silver, 2 bronze. */
const char *licensePrizeName(unsigned int grade);

#endif
