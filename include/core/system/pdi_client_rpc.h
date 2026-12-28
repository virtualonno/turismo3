#ifndef CORE_SYSTEM_PDI_CLIENT_RPC_H
#define CORE_SYSTEM_PDI_CLIENT_RPC_H

#include <sifrpc.h>

extern "C" {
int DeleteSema(int sema);
int WaitSema(int sema);
void SyncDCache(void *start, void *end);
int pdistdCreateSema(unsigned int argument);
void pdistdYieldThread(void);
int pdistdSignalSema(int sema);
}

int pdiSifCallRpc(sceSifClientData *cd, unsigned int fno, unsigned int mode,
                  void *send, int ssize, void *recv, int rsize,
                  sceSifEndFunc endFunc, void *endPara);
void pdiSifBindRpc(sceSifClientData *cd, unsigned int sid, unsigned int mode);

class PDIClientRpc {
public:
    int m_sema;
    sceSifClientData m_client;
    void *m_sendBuf;
    int m_sendSize;
    int m_busy;

    PDIClientRpc();
    virtual ~PDIClientRpc();
    virtual void onEnd();

    static void endCallback(void *arg);

    void bind(unsigned int sid);
    int call(unsigned int fno, unsigned int mode, void *recv, int rsize);
    void send(unsigned int fno, unsigned int mode);
    void unlock();
    void lock();
};

#endif /* CORE_SYSTEM_PDI_CLIENT_RPC_H */
