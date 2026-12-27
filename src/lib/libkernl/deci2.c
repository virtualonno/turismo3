/* PlayStation 2 EE kernel library (libkernl:deci2). */
#include <eekernel.h>
#include <deci2.h>

static u_int userarea[9];

int sceDeci2Open(u_short protocol, void *opt, void (*handler)(int, int, void *))
{
    u_int args[4];

    args[0] = protocol;
    args[1] = (u_int)opt;
    args[2] = (u_int)handler;
    args[3] = (u_int)userarea | 0x20000000;
    return Deci2Call(1, args);
}

int sceDeci2Close(int socket)
{
    u_int args[1];

    args[0] = socket;
    return Deci2Call(2, args);
}

int sceDeci2ReqSend(int socket, char dest)
{
    u_int args[2];

    args[0] = socket;
    args[1] = dest;
    return Deci2Call(3, args);
}

void sceDeci2Poll(int socket)
{
    u_int args[1];

    args[0] = socket;
    Deci2Call(4, args);
}

int sceDeci2ExRecv(int socket, void *buf, u_short len)
{
    u_int args[3];

    args[0] = socket;
    args[1] = (u_int)buf;
    args[2] = len;
    return Deci2Call(-5, args);
}

int sceDeci2ExSend(int socket, void *buf, u_short len)
{
    u_int args[3];

    args[0] = socket;
    args[1] = (u_int)buf;
    args[2] = len;
    return Deci2Call(-6, args);
}

int sceDeci2ExReqSend(int socket, char dest)
{
    u_int args[2];

    args[0] = socket;
    args[1] = dest;
    return Deci2Call(-7, args);
}

int sceDeci2ExLock(int socket)
{
    u_int args[1];

    args[0] = socket;
    return Deci2Call(-8, args);
}

int sceDeci2ExUnLock(int socket)
{
    u_int args[1];

    args[0] = socket;
    return Deci2Call(-9, args);
}

void kputs(u_int value)
{
    u_int args[1];

    args[0] = value;
    Deci2Call(16, args);
}
