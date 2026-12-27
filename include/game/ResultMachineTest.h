#ifndef INCLUDE_GAME_RESULTMACHINETEST_H
#define INCLUDE_GAME_RESULTMACHINETEST_H

#include "core/race/race_result.h"
#include "gt3/edition.h"

/* The results of a machine test: a time, or for the last test a top speed. */
class ResultMachineTest : public ResultImplementRecords {
    int useMaxSpeed;
    int test;

public:
    virtual void update(ResultContext *context);
    void setTest(int type);
#if GT3_EXTENDED_PHYSICS
    void shortenDelay();
#endif
};

#endif /* INCLUDE_GAME_RESULTMACHINETEST_H */
