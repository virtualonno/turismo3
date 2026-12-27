#include "loader/card_request.h"

namespace pdistd {

int cardDirectory(unsigned int port, unsigned int slot, const char *path, unsigned int mode,
                  int count, sceMcTblGetDir *entries) {
    CardRequest<sceMcFuncNoGetDir> request;
    while (sceMcGetDir(port, slot, const_cast<char *>(path), mode, count, entries))
        yieldThread();
    return request.wait();
}

}
