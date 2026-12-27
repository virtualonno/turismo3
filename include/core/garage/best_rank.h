#ifndef CORE_GARAGE_BEST_RANK_H
#define CORE_GARAGE_BEST_RANK_H

struct BestRank {
    int rank;
    int improve(int candidate);
};

int bestRankPackedSize();
unsigned loadBestRank(unsigned best, unsigned source);
unsigned saveBestRank(unsigned best, unsigned destination);

#endif
