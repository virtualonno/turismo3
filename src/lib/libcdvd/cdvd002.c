#include <libcdvd.h>

int sceCdPosToInt(sceCdlLOCCD *p)
{
    return (btoi(p->minute) * 60 + btoi(p->second)) * 75 + btoi(p->sector) - 150;
}
