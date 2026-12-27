#include <eekernel.h>
#include <libgraph.h>

u_int isceGsPutIMR(u_int imr)
{
    u_int old = iGsGetIMR();
    iGsPutIMR(imr);
    return old;
}
