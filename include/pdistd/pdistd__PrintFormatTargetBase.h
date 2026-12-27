#ifndef INCLUDE_PDISTD_PDISTD_PRINTFORMATTARGETBASE_H
#define INCLUDE_PDISTD_PDISTD_PRINTFORMATTARGETBASE_H

#include "common/types.h"
#include "pdistd/fwd.h"

struct pdistd__PrintFormatTargetBase {
    struct pdistd__PrintFormatTargetBase_vtbl *vt;
};

#endif /* INCLUDE_PDISTD_PDISTD_PRINTFORMATTARGETBASE_H */
