#ifndef INCLUDE_SERIALIZE_SERIALIZE_GHOSTDATA_H
#define INCLUDE_SERIALIZE_SERIALIZE_GHOSTDATA_H

#include "common/types.h"
#include "serialize/fwd.h"

struct Serialize__GhostData {
    /* base Serialize__Base layout unresolved */
    struct Serialize__GhostData_vtbl *vt;
};

#endif /* INCLUDE_SERIALIZE_SERIALIZE_GHOSTDATA_H */
