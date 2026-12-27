#ifdef __GNUG__
#pragma implementation "RaceBGMBase.h"
#endif

#include <float.h>
#include <new>
#include "core/system/heap_operations.h"

struct RaceBGMBase;
extern RaceBGMBase defaultEntryLabel;

#define RACE_BGM_BASE_OWNER
#include "game/RaceBGMBase.h"

extern unsigned char raceHeapStorage[];

void *RaceBGMBase::operator new(unsigned int size) {
    return pdistdAllocatorAllocate(raceHeapStorage, size, 16);
}

void RaceBGMBase::operator delete(void *ptr, unsigned int) {
    pdistdAllocatorFree(raceHeapStorage, ptr);
}

RaceBGMBase::RaceBGMBase() {}

RaceBGMBase::~RaceBGMBase() {}

RaceBGMBase defaultEntryLabel;

void RaceBGMBase::update() {}

float RaceBGMBase::duration() const {
    return FLT_MAX;
}

int RaceBGMBase::isPlaying() const {
    return 0;
}

void RaceBGMBase::play(int, int) {}

void RaceBGMBase::pause() {}

void RaceBGMBase::resume() {}

void RaceBGMBase::stop() {}
