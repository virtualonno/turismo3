#ifndef INCLUDE_GZIP_GZIP_INFLATEBASE_H
#define INCLUDE_GZIP_GZIP_INFLATEBASE_H

#include "common/types.h"
#include "gzip/fwd.h"

struct GZIP__InflateBase {
    struct GZIP__InflateBase_vtbl *vt;
};

#endif /* INCLUDE_GZIP_GZIP_INFLATEBASE_H */
