#ifndef CORE_RACE_LOOP_INTERVALS_H
#define CORE_RACE_LOOP_INTERVALS_H

struct LoopInterval {
    int index;
    float start, end;
};

struct LoopIntervals {
    int count, current;
    float length;
    LoopInterval intervals[1];

    float span(int index);
};

#endif
