#ifndef INCLUDE_SERIALIZE_SERIALIZE_BASE_H
#define INCLUDE_SERIALIZE_SERIALIZE_BASE_H

#include "common/types.h"
#include "serialize/fwd.h"

struct Serialize__Base {
    struct Serialize__Base_vtbl *vt;
};

#endif /* INCLUDE_SERIALIZE_SERIALIZE_BASE_H */
