#include "iop/libpdi.h"

static unsigned short s_monthDays[2][12] = {
    { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 },
    { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335 },
};

unsigned long long pdiGetSystemTime(void) {
    struct SysClock sc;

    GetSystemTime(&sc);
    return ((unsigned long long)sc.hi << 32) | sc.low;
}

unsigned long pdiGetSystemTimeSec(void) {
    struct SysClock sc;
    u_long sec;
    u_long usec;

    GetSystemTime(&sc);
    SysClock2USec(&sc, &sec, &usec);
    return sec;
}

unsigned int pdiDateToDays(unsigned int year, unsigned int month,
                           unsigned int day) {
    unsigned int days;
    unsigned int d;

    year %= 100;
    days = year * 365 + (year + 3) / 4;
    days += s_monthDays[(year & 3) == 0][month - 1];
    d = days - 1;
    return d + day;
}
