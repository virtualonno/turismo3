#include "core/garage/best_rank.h"

int BestRank::improve(int candidate) {
    if (candidate < rank) {
        rank = candidate;
        return 1;
    }
    return 0;
}

int bestRankPackedSize(void) {
    return 4;
}

unsigned int loadBestRank(unsigned int best, unsigned int source) {
    ((BestRank *)best)->rank = *(const int *)source;
    return source + sizeof(BestRank);
}

unsigned int saveBestRank(unsigned int best, unsigned int dest) {
    *(int *)dest = ((const BestRank *)best)->rank;
    return dest + sizeof(BestRank);
}
