#ifndef GT3_CHAMPIONSHIP_PROGRESS_H
#define GT3_CHAMPIONSHIP_PROGRESS_H

#include "race_organization.h"
#include <stddef.h>

struct ChampionshipProgress {
    struct Competitor {
        unsigned char equipment[488];
        int points;
        int gridPosition;
        unsigned char data[8];
    };
    unsigned char data[584];
    char series[32];
    char round[32];
    int current;
    int limit;
    int hasGrid;
    unsigned char seriesData[4];
    Competitor competitors[8];
    Competitor *competitor(int index) { return competitors + index; }
    int &pointsAt(int index) {
        char *base = reinterpret_cast<char *>(this);
        unsigned offset = index * sizeof(Competitor);
        return *reinterpret_cast<int *>(offset + base + offsetof(ChampionshipProgress, competitors) + offsetof(Competitor, points));
    }

    void prepareOpeningGrid(RaceOrganization *organization);
    void prepareNextGrid(RaceOrganization *organization);
    void prepareGrid(RaceOrganization *organization);
    void applyPositions(RaceOrganization *organization) const;
    int playerPosition(const RaceOrganization *organization) const;

    void advanceRound();
    void awardPoints(RaceOrganization *organization);
    void awardOpponentPoints(RaceOrganization *organization);
    void selectRound(const char *name, int continuing);
    void captureGrid(RaceOrganization *organization);
    void restoreGrid(RaceOrganization *organization);
    void restoreGridByLap(RaceOrganization *organization);
    int atEnd() const;
};

#endif
