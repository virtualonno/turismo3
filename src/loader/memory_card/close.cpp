#include "loader/card_request.h"

namespace pdistd {

int cardClose(int fd) {
    CardRequest<sceMcFuncNoClose> request;
    while (sceMcClose(fd))
        yieldThread();
    return request.wait();
}

}
