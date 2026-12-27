#include <eekernel.h>
#include <libgraph.h>

u_int sceGsPutIMR(u_int imr)
{
    u_int old = GsGetIMR();
    GsPutIMR(imr);
    return old;
}
