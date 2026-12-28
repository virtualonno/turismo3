#ifndef IOP_MODLOAD_H
#define IOP_MODLOAD_H

#include "iop/types.h"

/* modload ord 13: register callback that parses memory card KELF paths ("mc<slot><port>:") */
typedef int (*CheckKelfPathCallback_t)(const char *path, int *port, int *slot);

extern void SetCheckKelfPathCallback(CheckKelfPathCallback_t cb);

#endif /* IOP_MODLOAD_H */
