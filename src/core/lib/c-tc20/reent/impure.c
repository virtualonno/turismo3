#include <reent.h>

static struct _reent impureData = _REENT_INIT(impureData);
struct _reent *_impure_ptr = &impureData;
