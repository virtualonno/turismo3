#include <libcdvd.h>

sceCdlLOCCD *sceCdIntToPos(int i, sceCdlLOCCD *p)
{
    int sec;
    int min;

    i += 150;
    p->sector = itob(i % 75);
    sec = i / 75;
    p->second = itob(sec % 60);
    min = sec / 60;
    p->minute = itob(min);
    return p;
}
