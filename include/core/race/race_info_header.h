#ifndef GT3_CORE_RACE_RACE_INFO_HEADER_H
#define GT3_CORE_RACE_RACE_INFO_HEADER_H

struct RaceInfoHeader {
    int fields[18];
    int category;
    int reserved[2];
    const unsigned int *dispatch;
};

#endif
