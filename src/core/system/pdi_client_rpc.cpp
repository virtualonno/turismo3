#include "core/system/pdi_client_rpc.h"

void pdiSifBindRpc(sceSifClientData *cd, unsigned int sid, unsigned int mode) {
    cd->serve = 0;
    do {
        while (sceSifBindRpc(cd, sid, mode) < 0) {
            pdistdYieldThread();
        }
        pdistdYieldThread();
    } while (cd->serve == 0);
}

PDIClientRpc::PDIClientRpc() {
    m_sema = pdistdCreateSema(1);
    m_busy = 0;
}

PDIClientRpc::~PDIClientRpc() {
    DeleteSema(m_sema);
}

void PDIClientRpc::endCallback(void *arg) {
    PDIClientRpc *self = (PDIClientRpc *)arg;
    self->onEnd();
    self->m_busy = 0;
    pdistdSignalSema(self->m_sema);
}

void PDIClientRpc::bind(unsigned int sid) {
    pdiSifBindRpc(&m_client, sid, 0);
}

int PDIClientRpc::call(unsigned int fno, unsigned int mode, void *recv, int rsize) {
    m_busy = 1;
    while (pdiSifCallRpc(&m_client, fno, mode, m_sendBuf, m_sendSize,
                         recv, rsize, endCallback, this) != 0) {
        pdistdYieldThread();
    }
    return 0;
}

void PDIClientRpc::send(unsigned int fno, unsigned int mode) {
    WaitSema(m_sema);
    call(fno, mode, 0, 0);
}

void PDIClientRpc::onEnd() {}

void PDIClientRpc::unlock() {
    pdistdSignalSema(m_sema);
}

void PDIClientRpc::lock() {
    WaitSema(m_sema);
}
