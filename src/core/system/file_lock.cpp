#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>

namespace pdistd {

int fileSema = -1;

int lockFileIO() {
    int id = fileSema;
    if (id == -1) {
        id = pdistdCreateSema(1);
        fileSema = id;
    }
    return WaitSema(id);
}

} // namespace pdistd
