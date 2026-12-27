#ifndef INCLUDE_PDISTD_PDISTD_ALLOCATOR_H
#define INCLUDE_PDISTD_PDISTD_ALLOCATOR_H

#include "common/types.h"
#include "pdistd/fwd.h"

struct pdistd__Allocator {
    struct pdistd__Allocator_vtbl *vt;
};

#endif /* INCLUDE_PDISTD_PDISTD_ALLOCATOR_H */
