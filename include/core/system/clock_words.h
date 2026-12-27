#ifndef CORE_SYSTEM_CLOCK_WORDS_H
#define CORE_SYSTEM_CLOCK_WORDS_H

#include "core/system/pdi_cdvd_rpc.h"

namespace gt2k_menu {
struct CardClock;
void readSystemClock(CardClock *out);
}

namespace gameClock {
struct ClockSet {
    CdClock system, local, gmt;
};

void update();
void readLocalClock(CdClock *out);
void readGmtClock(CdClock *out);
unsigned highWord();
unsigned lowWord();
}

#endif
