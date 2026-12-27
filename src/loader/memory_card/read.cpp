#include "loader/card_request.h"

namespace pdistd {

int cardRead(int fd, void *data, int size) {
    CardRequest<sceMcFuncNoRead> request;
    while (sceMcRead(fd, data, size))
        yieldThread();
    return request.wait();
}

}
