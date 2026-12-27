/* PlayStation 2 Tool Chain 2.0 math library (libm). */
#include "fdlibm.h"

double fabs(double x)
{
    __uint32_t high;
    GET_HIGH_WORD(high, x);
    SET_HIGH_WORD(x, high & 0x7fffffff);
    return x;
}
