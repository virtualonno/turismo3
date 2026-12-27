#include "ee_hw.h"
#include "core/system/clock_words.h"

extern "C" int disableInterrupts();

namespace gameClock {
unsigned long long rawClock = 0;
static ClockSet pendingClocks, currentClocks;

void update() {
    rawClock = pdicdvd::readClockRaw();
    pdicdvd::decodeClock(&pendingClocks.system, rawClock);
    pdicdvd::decodeClockLocal(&pendingClocks.local, rawClock);
    pdicdvd::decodeClockGmt(&pendingClocks.gmt, rawClock);
    int enabled = disableInterrupts();
    currentClocks = pendingClocks;
    if (enabled) ee_ei();
}

unsigned highWord() {
    return rawClock >> 32;
}

unsigned lowWord() {
    return rawClock & 0xffffffffULL;
}
}

void gt2k_menu::readSystemClock(CardClock *out) {
    int enabled = disableInterrupts();
    *(CdClock *)out = gameClock::currentClocks.system;
    if (enabled) ee_ei();
}

namespace gameClock {
void readLocalClock(CdClock *out) {
    int enabled = disableInterrupts();
    *out = currentClocks.local;
    if (enabled) ee_ei();
}

void readGmtClock(CdClock *out) {
    int enabled = disableInterrupts();
    *out = currentClocks.gmt;
    if (enabled) ee_ei();
}
}
