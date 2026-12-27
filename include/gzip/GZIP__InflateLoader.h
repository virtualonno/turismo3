#ifndef INCLUDE_GZIP_GZIP_INFLATELOADER_H
#define INCLUDE_GZIP_GZIP_INFLATELOADER_H

#include "common/types.h"
#include "gzip/fwd.h"

struct GZIP__InflateLoader {
    /* base GZIP__InflateBase layout unresolved */
    struct GZIP__InflateLoader_vtbl *vt;
};

#endif /* INCLUDE_GZIP_GZIP_INFLATELOADER_H */
