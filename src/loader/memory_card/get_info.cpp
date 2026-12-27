#include "loader/card_request.h"

namespace pdistd {

int cardInfo(unsigned int port, unsigned int slot, int *type, int *freeBlocks, int *formatted) {
    CardRequest<sceMcFuncNoCardInfo> request;
    while (sceMcGetInfo(port, slot, type, freeBlocks, formatted))
        yieldThread();
    return request.wait();
}

}
