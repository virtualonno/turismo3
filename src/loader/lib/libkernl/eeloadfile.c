/* PlayStation 2 EE kernel library (libkernl/eeloadfile.c). */
#include <sifrpc.h>
#include <string.h>
#include "core/lib/kernel.h"
#include "core/lib/eeloadfile.h"

static union LoaderPacket _senddata __attribute__((aligned(64)));

static sceSifClientData cd __attribute__((aligned(64)));
static char _lf_version[4];
static int _bind_check = -1;
char *_lf_alt_version = "....";

static int _lf_bind(void)
{
    int delay, result;

    if (_bind_check < 0) {
        while (1) {
            if (sceSifBindRpc(&cd, 0x80000006, 0) < 0)
                return -1;
            if (cd.serve) {
                _bind_check = 0;
                result = sceSifCallRpc(&cd, 255, 0, 0, 0, &_senddata, 4, 0, 0);
                if (result < 0)
                    return -65537;
                memcpy(_lf_version, &_senddata, 4);
                return 0;
            }
            for (delay = 0x100000; delay--; )
                ;
        }
    }
    return 0;
}

static int _lf_check_version(void)
{
    const char *version = __ps2_klibinfo__ + 12;
    int ret = 0;

    if (memcmp(_lf_version, version, 4) != 0 &&
        memcmp(_lf_version, _lf_alt_version, 4) != 0 &&
        memcmp(version, _lf_alt_version, 4) != 0)
        ret = 1;
    return ret;
}

int sceSifLoadFileReset(void)
{
    _bind_check = -1;
    memset(_lf_version, 0, 4);
    return 0;
}

static int _sceSifLoadModuleBuffer(const void *addr, int arglen, const char *args, int *mod_res)
{
    if (_lf_bind() < 0)
        return -65536;
    if (_lf_check_version())
        return -65540;
    _senddata.load.source.addr = addr;
    if (args) {
        if (arglen >= 253) {
            memcpy(_senddata.load.payload.args, args, 252);
            _senddata.load.bufferArglen = 252;
        } else {
            memcpy(_senddata.load.payload.args, args, arglen);
            _senddata.load.bufferArglen = arglen;
        }
    } else {
        _senddata.load.bufferArglen = 0;
    }
    if (sceSifCallRpc(&cd, 6, 0, &_senddata, sizeof(_senddata.load),
                      &_senddata, sizeof(_senddata.moduleResult), 0, 0) < 0)
        return -65537;
    {
        int id = _senddata.moduleResult[0];
        *mod_res = _senddata.moduleResult[1];
        return id;
    }
}

int sceSifLoadModuleBuffer(const void *addr, int arglen, const char *args)
{
    int dummy;
    return _sceSifLoadModuleBuffer(addr, arglen, args, &dummy);
}

int sceSifLoadStartModuleBuffer(const void *addr, int arglen, const char *args, int *mod_res)
{
    return _sceSifLoadModuleBuffer(addr, arglen, args, mod_res);
}

static int _sceSifLoadModule(const char *path, int arglen, const char *args, int *mod_res, unsigned int command)
{
    if (_lf_bind() < 0)
        return -65536;
    if (_lf_check_version())
        return -65540;
    strncpy(_senddata.load.path, path, sizeof(_senddata.load.path));
    _senddata.load.path[251] = 0;
    if (args) {
        if (arglen >= 253) {
            memcpy(_senddata.load.payload.args, args, 252);
            _senddata.load.source.arglen = 252;
        } else {
            memcpy(_senddata.load.payload.args, args, arglen);
            _senddata.load.source.arglen = arglen;
        }
    } else {
        _senddata.load.payload.args[0] = 0;
        _senddata.load.source.arglen = 0;
    }
    if (sceSifCallRpc(&cd, command, 0, &_senddata, sizeof(_senddata.load),
                      &_senddata, sizeof(_senddata.moduleResult), 0, 0) < 0)
        return -65537;
    {
        int id = _senddata.moduleResult[0];
        *mod_res = _senddata.moduleResult[1];
        return id;
    }
}

int sceSifLoadModule(const char *path, int arglen, const char *args)
{
    int dummy;
    return _sceSifLoadModule(path, arglen, args, &dummy, 0);
}

int sceSifLoadStartModule(const char *path, int arglen, const char *args, int *mod_res)
{
    return _sceSifLoadModule(path, arglen, args, mod_res, 0);
}

static int _sceSifLoadElfPart(const char *path, const char *section, sceExecData *exec, int command)
{
    if (_lf_bind() < 0)
        return -65536;
    if (_lf_check_version())
        return -65540;
    strncpy(_senddata.load.path, path, sizeof(_senddata.load.path));
    _senddata.load.path[251] = 0;
    strncpy(_senddata.load.payload.section, section, sizeof(_senddata.load.payload.section));
    _senddata.load.payload.section[251] = 0;
    if (sceSifCallRpc(&cd, command, 0, &_senddata, sizeof(_senddata.load),
                      &_senddata, 16, 0, 0) < 0)
        return -65537;
    if (!_senddata.result.epc)
        return -65539;
    exec->epc = _senddata.result.epc;
    exec->gp = _senddata.result.gp;
    return 0;
}

int sceSifLoadElfPart(const char *path, const char *section, sceExecData *exec)
{
    return _sceSifLoadElfPart(path, section, exec, 1);
}

int sceSifLoadElf(const char *path, sceExecData *exec)
{
    return _sceSifLoadElfPart(path, "all", exec, 1);
}

int sceSifGetIopAddr(const char *name, void *value, int width)
{
    unsigned int address = (unsigned int)name;

    if (_lf_bind() < 0)
        return -65536;
    if ((unsigned int)width > SCE_SIF_TYPEINT)
        return -65538;
    _senddata.memory.address = address;
    _senddata.memory.width = width;
    if (sceSifCallRpc(&cd, 3, 0, &_senddata, sizeof(_senddata.memory),
                      &_senddata, sizeof(_senddata.memory), 0, 0) < 0)
        return -65537;
    if (width == SCE_SIF_TYPECHAR)
        *(unsigned char *)value = _senddata.value.byte;
    else if (width == SCE_SIF_TYPESHORT)
        *(unsigned short *)value = _senddata.value.half;
    else if (width == SCE_SIF_TYPEINT)
        *(unsigned int *)value = _senddata.value.word;
    else
        return -65538;
    return 0;
}

int sceSifSetIopAddr(const char *name, const void *value, int width)
{
    unsigned int address = (unsigned int)name;

    if (_lf_bind() < 0)
        return -65536;
    _senddata.memory.address = address;
    _senddata.memory.width = width;
    if (width == SCE_SIF_TYPECHAR)
        _senddata.memory.data.byte = *(const unsigned char *)value;
    else if (width == SCE_SIF_TYPESHORT)
        _senddata.memory.data.half = *(const unsigned short *)value;
    else if (width == SCE_SIF_TYPEINT)
        _senddata.memory.data.word = *(const unsigned int *)value;
    else
        return -65538;
    if (sceSifCallRpc(&cd, 2, 0, &_senddata, sizeof(_senddata.memory), &_senddata, 16, 0, 0) < 0)
        return -65537;
    return 0;
}
