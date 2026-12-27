#include "lib/c-tc20/errno/errno.c"

static struct _reent impureData = _REENT_INIT(impureData);
struct _reent *_impure_ptr = &impureData;
