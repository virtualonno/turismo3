#include "core/system/pdi_client_rpc.h"

int pdiSifCallRpc(sceSifClientData *cd, unsigned int fno, unsigned int mode,
                  void *send, int ssize, void *recv, int rsize,
                  sceSifEndFunc endFunc, void *endPara) {
    if (send != 0) {
        ssize = (ssize + 15) & -16;
        SyncDCache(send, (char *)send + ssize);
    }
    if (recv != 0) {
        SyncDCache(recv, (char *)recv + rsize);
    }
    return sceSifCallRpc(cd, fno, mode | SIF_RPCM_NOWBDC,
                         send, ssize, recv, rsize, endFunc, endPara);
}
