#ifndef INCLUDE_MODELSET_MODELSET_CALLBACK_H
#define INCLUDE_MODELSET_MODELSET_CALLBACK_H

#include "common/types.h"
#include "modelset/fwd.h"

struct ModelSet__Callback {
    struct ModelSet__Callback_vtbl *vt;
};

#endif /* INCLUDE_MODELSET_MODELSET_CALLBACK_H */
