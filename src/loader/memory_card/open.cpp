#include "loader/card_request.h"

namespace pdistd {

int cardOpen(unsigned int port, unsigned int slot, const char *path, int flags) {
    CardRequest<sceMcFuncNoOpen> request;
    while (sceMcOpen(port, slot, const_cast<char *>(path), flags))
        yieldThread();
    return request.wait();
}

}
