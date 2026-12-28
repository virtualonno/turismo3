/* PlayStation 2 EE kernel library (libkernl:sifrpc). */
#include <eekernel.h>
#include <eeregs.h>
#include <sif.h>
#include <sifcmd.h>
#include <sifrpc.h>

/* The answer to a bind request. */
struct BindResult {
    sceSifServeData *server;
    void *buffer;
    void *callbackBuffer;
};

struct RpcWirePacket {
    sceSifCmdHdr header;
    unsigned int flags;
    void *packet;
    unsigned int id;
    sceSifClientData *client;
    unsigned int command;
    /* A packet fills 64 bytes. The body depends on the command it answers. */
    union {
        struct BindResult bind;
        unsigned int words[7];
    } body;
};

struct CallArguments {
    sceSifClientData *client;
    unsigned int command;
    int sendSize;
    void *recv;
    int recvSize;
    int reply;
    sceSifServeData *server;
    unsigned int reserved[2];
};

/* The request sceSifCallRpc sends and _request_call queues. */
struct CallPacket {
    sceSifCmdHdr header;
    unsigned int flags;
    void *self;
    unsigned int id;
    union {
        struct CallArguments call;
        unsigned int words[9];
    } body;
};

struct SifRpcState {
    unsigned int nextId;
    struct RpcWirePacket *packets;
    int packetCount;
    int reservedPacket;
    int reserved;
    struct RpcWirePacket *responses;
    int responseCount;
    struct RpcWirePacket *indexedResponses;
    int indexedCount;
    int responseIndex;
    sceSifQueueData *queues;
};

static int _sceSifInitCheck = 0;
static unsigned char _packet_buffer[32][64] __attribute__((aligned(64)));
static unsigned char _free_buffer[32][64] __attribute__((aligned(64)));
static unsigned char _indexed_response_buffer[32][64] __attribute__((aligned(64)));
static struct SifRpcState _data_table;

static void _request_end(void *data, void *state);
static void _request_bind(void *data, void *state);
static void _request_call(void *data, void *state);
static void _request_rdata(void *data, void *state);

void sceSifInitRpc(unsigned int mode)
{
    struct SifRpcState *state;
    sceSifCmdHdr *init;

    DI();
    if (_sceSifInitCheck) {
        EI();
        return;
    }
    _sceSifInitCheck = 1;
    EI();
    sceSifInitCmd();
    DI();
    state = &_data_table;
    state->packets = (struct RpcWirePacket *)((unsigned int)_packet_buffer | 0x20000000);
    state->packetCount = 32;
    state->reservedPacket = 0;
    state->reserved = 0;
    state->responses = (struct RpcWirePacket *)((unsigned int)_free_buffer | 0x20000000);
    state->responseCount = 32;
    state->indexedResponses = (struct RpcWirePacket *)((unsigned int)_indexed_response_buffer | 0x20000000);
    state->indexedCount = 32;
    state->responseIndex = 0;
    state->nextId = 1;

    sceSifAddCmdHandler(SIF_CMDI_SYSTEM | 8, _request_end, state);
    sceSifAddCmdHandler(SIF_CMDI_SYSTEM | 9, _request_bind, state);
    sceSifAddCmdHandler(SIF_CMDI_SYSTEM | 10, _request_call, state);
    sceSifAddCmdHandler(SIF_CMDI_SYSTEM | 12, _request_rdata, state);
    EI();

    if (sceSifGetReg(SIF_CMDC_INIT_CMD))
        return;

    init = (sceSifCmdHdr *)_packet_buffer[1];
    init->opt = 1;
    sceSifSendCmd(SIF_CMDC_INIT_CMD, init, sizeof(*init), 0, 0, 0);
    while (!sceSifGetSreg(0))
        ;
    sceSifSetReg(SIF_CMDC_INIT_CMD, 1);
}

void sceSifExitRpc(void)
{
    sceSifExitCmd();
    _sceSifInitCheck = 0;
}

static void *_sceRpcGetPacket(void *data)
{
    struct RpcPacket {
        sceSifCmdHdr header;
        unsigned int flags;
        void *self;
        unsigned int id;
        unsigned int payload[9];
    } *packet;
    struct RpcState {
        unsigned int nextId;
        struct RpcPacket *packets;
        int packetCount;
    } *state = (struct RpcState *)data;
    int i;
    unsigned int id;

    DI();
    packet = state->packets;
    for (i = 0; i < state->packetCount; ++i, ++packet) {
        if (!(packet->flags & 1)) {
            packet->flags = ((unsigned int)i << 16) | 5;
            if (++state->nextId == 1)
                id = state->nextId++;
            else
                id = state->nextId;
            packet->id = id;
            packet->self = packet;
            EI();
            return packet;
        }
    }
    EI();
    return 0;
}

static void _sceRpcFreePacket(void *data)
{
    struct RpcWirePacket *packet = (struct RpcWirePacket *)data;
    packet->flags &= ~1U;
    packet->id = 0;
}

static void *_sceRpcGetFPacket(void *data)
{
    struct SifRpcState *state = (struct SifRpcState *)data;
    state->responseIndex %= state->responseCount;
    return &state->responses[state->responseIndex++];
}

static void *_sceRpcGetFPacket2(void *data, int index)
{
    struct SifRpcState *state = (struct SifRpcState *)data;
    if (index < 0 || index >= state->indexedCount)
        return _sceRpcGetFPacket(data);
    return &state->indexedResponses[index];
}

static void _request_end(void *data, void *state)
{
    struct RpcWirePacket *packet = (struct RpcWirePacket *)data;
    sceSifClientData *client;
    sceSifRpcData *rpc;

    switch (packet->command) {
    case SIF_CMDI_SYSTEM | 10:
        client = (sceSifClientData *)packet->client;
        if (client->func)
            client->func(client->para);
        break;
    case SIF_CMDI_SYSTEM | 9:
        client = (sceSifClientData *)packet->client;
        client->serve = packet->body.bind.server;
        client->buff = packet->body.bind.buffer;
        client->cbuff = packet->body.bind.callbackBuffer;
        break;
    case SIF_CMDI_SYSTEM | 12:
        break;
    }
    rpc = (sceSifRpcData *)packet->client;
    if (rpc->tid >= 0)
        iSignalSema(rpc->tid);
    _sceRpcFreePacket(rpc->paddr);
    rpc->paddr = 0;
}

static void _request_rdata(void *data, void *state)
{
    struct RpcOtherData {
        sceSifCmdHdr header;
        unsigned int flags;
        void *packet;
        unsigned int id;
        sceSifReceiveData *receive;
        union RpcArgument { void *address; int value; } src, dest, size;
        unsigned int reserved[5];
    } *request = (struct RpcOtherData *)data;
    struct RpcWirePacket *reply = (struct RpcWirePacket *)_sceRpcGetFPacket(state);

    reply->packet = request->packet;
    reply->client = (sceSifClientData *)request->receive;
    reply->command = SIF_CMDI_SYSTEM | 12;
    isceSifSendCmd(SIF_CMDI_SYSTEM | 8, reply, sizeof(*reply),
                   request->src.address, request->dest.address, request->size.value);
}

int sceSifGetOtherData(sceSifReceiveData *receive, void *src, void *dest, int size, unsigned int mode)
{
    struct RpcOtherData {
        sceSifCmdHdr header;
        unsigned int flags;
        void *packet;
        unsigned int id;
        sceSifReceiveData *receive;
        void *src;
        void *dest;
        int size;
        unsigned int reserved[5];
    } *packet;
    struct SemaParam sema;

    packet = (struct RpcOtherData *)_sceRpcGetPacket(&_data_table);
    if (!packet)
        return -SIF_RPCE_GETP;
    receive->rpcd.pid = packet->id;
    receive->rpcd.paddr = packet;
    packet->src = src;
    packet->dest = dest;
    packet->size = size;
    packet->packet = packet;
    packet->receive = receive;
    if (!(mode & SIF_RPCM_NOWAIT)) {
        sema.initCount = 0;
        sema.maxCount = 1;
        receive->rpcd.tid = CreateSema(&sema);
        if (receive->rpcd.tid < 0) {
            _sceRpcFreePacket(packet);
            return -SIF_RPCE_CSEMA;
        }
        if (!sceSifSendCmd(SIF_CMDI_SYSTEM | 12, packet, sizeof(*packet), 0, 0, 0)) {
            _sceRpcFreePacket(packet);
            DeleteSema(receive->rpcd.tid);
            return -SIF_RPCE_SENDP;
        }
        WaitSema(receive->rpcd.tid);
        DeleteSema(receive->rpcd.tid);
    } else {
        receive->rpcd.tid = -1;
        if (!sceSifSendCmd(SIF_CMDI_SYSTEM | 12, packet, sizeof(*packet), 0, 0, 0)) {
            _sceRpcFreePacket(packet);
            return -SIF_RPCE_SENDP;
        }
    }
    return 0;
}

static sceSifServeData *_search_svdata(unsigned int service, void *data)
{
    struct SifRpcState *state = (struct SifRpcState *)data;
    sceSifQueueData *queue;
    sceSifServeData *server;

    for (queue = state->queues; queue; queue = queue->next) {
        for (server = queue->link; server; server = server->link) {
            if (server->command == service)
                return server;
        }
    }
    return 0;
}

static void _request_bind(void *data, void *state)
{
    struct RpcBind {
        sceSifCmdHdr header;
        unsigned int flags;
        struct RpcBind *packet;
        unsigned int id;
        sceSifClientData *client;
        union { unsigned int service; void *src; } argument;
    } *request = (struct RpcBind *)data;
    struct RpcWirePacket *reply = (struct RpcWirePacket *)_sceRpcGetFPacket(state);
    sceSifServeData *server;

    reply->packet = request->packet;
    reply->client = request->client;
    reply->command = SIF_CMDI_SYSTEM | 9;
    server = _search_svdata(request->argument.service, state);
    if (!server) {
        reply->body.bind.server = 0;
        reply->body.bind.buffer = 0;
        reply->body.bind.callbackBuffer = 0;
    } else {
        reply->body.bind.server = server;
        reply->body.bind.buffer = server->buff;
        reply->body.bind.callbackBuffer = server->cbuff;
    }
    isceSifSendCmd(SIF_CMDI_SYSTEM | 8, reply, sizeof(*reply), 0, 0, 0);
}

int sceSifBindRpc(sceSifClientData *client, unsigned int command, unsigned int mode)
{
    struct RpcWirePacket *packet;
    struct SemaParam sema;

    client->command = 0;
    client->serve = 0;
    packet = (struct RpcWirePacket *)_sceRpcGetPacket(&_data_table);
    if (!packet)
        return -SIF_RPCE_GETP;
    client->rpcd.pid = packet->id;
    client->rpcd.paddr = packet;
    packet->command = command;
    packet->packet = packet;
    packet->client = client;
    if (!(mode & SIF_RPCM_NOWAIT)) {
        sema.initCount = 0;
        sema.maxCount = 1;
        client->rpcd.tid = CreateSema(&sema);
        if (client->rpcd.tid < 0) {
            _sceRpcFreePacket(packet);
            return -SIF_RPCE_CSEMA;
        }
        if (!sceSifSendCmd(SIF_CMDI_SYSTEM | 9, packet, sizeof(*packet), 0, 0, 0)) {
            _sceRpcFreePacket(packet);
            DeleteSema(client->rpcd.tid);
            return -SIF_RPCE_SENDP;
        }
        WaitSema(client->rpcd.tid);
        DeleteSema(client->rpcd.tid);
    } else {
        client->rpcd.tid = -1;
        if (!sceSifSendCmd(SIF_CMDI_SYSTEM | 9, packet, sizeof(*packet), 0, 0, 0)) {
            _sceRpcFreePacket(packet);
            return -SIF_RPCE_SENDP;
        }
    }
    return 0;
}

static void _request_call(void *data, void *state)
{
    struct CallPacket *packet = (struct CallPacket *)data;
    sceSifServeData *server = packet->body.call.server;
    sceSifQueueData *queue = server->base;

    if (!queue->start)
        queue->start = server;
    else
        queue->end->next = server;
    queue->end = server;
    server->client = packet->body.call.client;
    server->paddr = packet->self;
    server->fno = packet->body.call.command;
    server->size = packet->body.call.sendSize;
    server->receive = packet->body.call.recv;
    server->rsize = packet->body.call.recvSize;
    server->rmode = packet->body.call.reply;
    server->rid = packet->flags;
    if (queue->key >= 0 && !queue->active)
        iWakeupThread(queue->key);
}

int sceSifCallRpc(sceSifClientData *client, unsigned int command, unsigned int mode,
                  void *send, int sendSize, void *recv, int recvSize,
                  sceSifEndFunc end, void *arg)
{
    struct CallPacket *packet;
    struct SemaParam sema;

    packet = (struct CallPacket *)_sceRpcGetPacket(&_data_table);
    if (!packet)
        return -SIF_RPCE_GETP;
    client->rpcd.pid = packet->id;
    client->rpcd.paddr = packet;
    client->func = end;
    client->para = arg;
    packet->body.call.command = command;
    packet->body.call.sendSize = sendSize;
    packet->body.call.recv = recv;
    packet->body.call.recvSize = recvSize;
    packet->self = packet;
    packet->body.call.server = client->serve;
    packet->body.call.client = client;
    if (!(mode & SIF_RPCM_NOWBDC)) {
        if (send == recv) {
            int maxSize = (sendSize < recvSize) ? recvSize : sendSize;
            sceSifWriteBackDCache(send, maxSize);
        } else {
            if (sendSize > 0)
                sceSifWriteBackDCache(send, sendSize);
            if (recvSize > 0)
                sceSifWriteBackDCache(recv, recvSize);
        }
    }
    if (mode & SIF_RPCM_NOWAIT) {
        if (!end)
            packet->body.call.reply = 0;
        else
            packet->body.call.reply = 1;
        client->rpcd.tid = -1;
        if (!sceSifSendCmd(SIF_CMDI_SYSTEM | 10, packet, sizeof(*packet), send, client->buff, sendSize)) {
            _sceRpcFreePacket(packet);
            return -SIF_RPCE_SENDP;
        }
    } else {
        sema.initCount = 0;
        sema.maxCount = 1;
        client->rpcd.tid = CreateSema(&sema);
        if (client->rpcd.tid < 0) {
            _sceRpcFreePacket(packet);
            return -SIF_RPCE_CSEMA;
        }
        packet->body.call.reply = 1;
        if (!sceSifSendCmd(SIF_CMDI_SYSTEM | 10, packet, sizeof(*packet), send, client->buff, sendSize)) {
            DeleteSema(client->rpcd.tid);
            _sceRpcFreePacket(packet);
            return -SIF_RPCE_SENDP;
        }
        WaitSema(client->rpcd.tid);
        DeleteSema(client->rpcd.tid);
    }
    return 0;
}

int sceSifCheckStatRpc(sceSifRpcData *rpc)
{
    struct Packet {
        unsigned int header[4];
        unsigned int flags;
        void *self;
        unsigned int id;
    } *packet = (struct Packet *)rpc->paddr;

    if (!packet || rpc->pid != packet->id || !(packet->flags & 1))
        return 0;
    return 1;
}

void sceSifSetRpcQueue(sceSifQueueData *queue, int key)
{
    struct SifRpcState *state;
    sceSifQueueData *tail;

    DI();
    state = &_data_table;
    queue->key = key;
    queue->active = 0;
    queue->link = 0;
    queue->start = 0;
    queue->end = 0;
    queue->next = 0;
    if (!state->queues)
        state->queues = queue;
    else {
        tail = state->queues;
        while (tail->next)
            tail = tail->next;
        tail->next = queue;
    }
    EI();
}

void sceSifRegisterRpc(sceSifServeData *server, unsigned int command,
                       sceSifRpcFunc func, void *buff, sceSifRpcFunc cfunc,
                       void *cbuff, sceSifQueueData *queue)
{
    sceSifServeData *tail;
    volatile sceSifServeData *entry = server;

    DI();
    entry->next = 0;
    entry->link = 0;
    entry->command = command;
    entry->func = func;
    server->buff = buff;
    server->cfunc = cfunc;
    server->cbuff = cbuff;
    server->base = queue;
    if (!queue->link)
        queue->link = server;
    else {
        for (tail = queue->link; tail->link; tail = tail->link)
            ;
        tail->link = server;
    }
    EI();
}

sceSifServeData *sceSifRemoveRpc(sceSifServeData *server, sceSifQueueData *queue)
{
    sceSifServeData *prev;

    DI();
    prev = queue->link;
    if (prev == server)
        queue->link = prev->link;
    else {
        while (prev) {
            if (prev->link == server) {
                prev->link = server->link;
                break;
            }
            prev = prev->link;
        }
    }
    EI();
    return prev;
}

sceSifQueueData *sceSifRemoveRpcQueue(sceSifQueueData *queue)
{
    struct SifRpcState *state;
    sceSifQueueData *prev;

    DI();
    state = &_data_table;
    prev = state->queues;
    if (prev == queue)
        state->queues = prev->next;
    else {
        while (prev) {
            if (prev->next == queue) {
                prev->next = queue->next;
                break;
            }
            prev = prev->next;
        }
    }
    EI();
    return prev;
}

sceSifServeData *sceSifGetNextRequest(sceSifQueueData *queue)
{
    sceSifServeData *request;

    DI();
    request = queue->start;
    if (!request)
        queue->active = 0;
    else {
        queue->active = 1;
        queue->start = request->next;
    }
    EI();
    return request;
}

void sceSifExecRequest(sceSifServeData *server)
{
    struct Reply {
        sceSifCmdHdr header;
        unsigned int flags;
        void *self;
        unsigned int id;
        sceSifClientData *client;
        unsigned int command;
        unsigned int reserved[7];
    } *packet;
    sceSifDmaData dma[2];
    int count, delay;
    int size = 0;
    unsigned int rid, transfer;
    void *result;

    result = server->func(server->fno, server->buff, server->size);
    if (result)
        size = server->rsize;
    if (server->size > 0)
        sceSifWriteBackDCache(server->buff, server->size);
    if (size > 0)
        sceSifWriteBackDCache(result, size);

    DI();
    rid = server->rid;
    if (rid & 4)
        packet = (struct Reply *)_sceRpcGetFPacket2(&_data_table, rid >> 16);
    else
        packet = (struct Reply *)_sceRpcGetFPacket(&_data_table);
    EI();

    packet->command = SIF_CMDI_SYSTEM | 10;
    packet->client = server->client;
    if (server->rmode) {
        while (!sceSifSendCmd(SIF_CMDI_SYSTEM | 8, packet, sizeof(*packet), result,
                              server->receive, size))
            ;
    } else {
        packet->id = 0;
        packet->flags = 0;
        count = 0;
        if (size > 0) {
            dma[count].data = (unsigned int)result;
            dma[count].addr = (unsigned int)server->receive;
            dma[count].size = size;
            dma[count].mode = 0;
            ++count;
        }
        dma[count].data = (unsigned int)packet;
        dma[count].addr = (unsigned int)server->paddr;
        dma[count].size = sizeof(*packet);
        dma[count].mode = 0;
        ++count;

        do {
            transfer = sceSifSetDma(dma, count);
            if (transfer)
                break;
            delay = 0x100000;
            while (delay--)
                ;
        } while (!transfer);
    }
}

void sceSifRpcLoop(sceSifQueueData *queue)
{
    sceSifServeData *request;

    for (;;) {
        while ((request = sceSifGetNextRequest(queue)) != 0)
            sceSifExecRequest(request);
        SleepThread();
    }
}
