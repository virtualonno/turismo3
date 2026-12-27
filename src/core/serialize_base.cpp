#include "core/system/serialize.h"
#include <string.h>

namespace GZIP {
unsigned int crc32(const unsigned char *data, unsigned int length);
}

namespace Serialize {

ClassInfo *ClassInfo::s_head = 0;
ClassOps Base::s_classOps = { Base::createInstance, Base::destroyInstance };
ClassInfo Base::s_classInfo("Base", &Base::s_classOps);

ClassInfo *ClassInfo::find(const char *name) {
    ClassInfo *cur = s_head;
    while (cur != 0) {
        if (strcmp(cur->m_name, name) == 0) {
            break;
        }
        cur = cur->m_next;
    }
    return cur;
}

ClassInfo::ClassInfo(const char *name, const ClassOps *ops) {
    ClassInfo *prev = s_head;
    m_name = name;
    m_next = prev;
    m_ops = ops;
    s_head = this;
}

ClassInfo::~ClassInfo() {}

ClassInfo *Base::getClassInfo() {
    return &s_classInfo;
}

Base *Base::createInstance() {
    return 0;
}

void Base::destroyInstance(Base *) {}

Base::Base() {}

Base::~Base() {}

int Base::getAlignedSize() {
    int hdr = getHeaderSize();
    int total = hdr + getDataSize();
    return (total + 63) & ~63;
}

int Base::getHeaderSize() {
    return ((int)strlen(s_classInfo.m_name) + 80) & ~63;
}

void *Base::writeHeader(void *bufPtr) {
    Header *buf = (Header *)bufPtr;
    int hdrSize = getHeaderSize();
    memset(buf, 0, hdrSize);
    buf->hdrSize = hdrSize;
    buf->dataSize = getDataSize();
    buf->minorVer = (unsigned short)getMinorVer();
    buf->majorVer = (unsigned short)getMajorVer();
    strcpy((char *)buf + 16, s_classInfo.m_name);
    return (char *)buf + buf->hdrSize;
}

const void *Base::readHeader(Header *outPtr, const void *bufPtr) {
    PackedHeader *out = (PackedHeader *)outPtr;
    const PackedHeader *buf = (const PackedHeader *)bufPtr;
    *out = *buf;
    return (const char *)buf + *(const int *)bufPtr;
}

int Base::checkVersion(const void *buf, void *) {
    Header hdr;
    readHeader(&hdr, buf);
    if (hdr.majorVer != getMajorVer()) {
        return 2;
    }
    if (hdr.minorVer != getMinorVer()) {
        return 1;
    }
    return 0;
}

const void *Base::unpack(void *buf, void *dst) {
    if (!verifyAndDecode(buf)) {
        return 0;
    }
    return unpackData(buf, dst);
}

void *Base::pack(void *buf) {
    void *res = packData(buf);
    encodeAndSign(buf);
    return res;
}

int Base::verifyAndDecode(void *hdrPtr) {
    Header *hdr = (Header *)hdrPtr;
    unsigned char *payload = (unsigned char *)hdr + hdr->hdrSize;
    if (hdr->checksum != GZIP::crc32(payload, hdr->dataSize)) {
        return 0;
    }
    unsigned char *p = payload;
    unsigned char *end = p + hdr->dataSize;
    while (p != end) {
        *p = (unsigned char)(~(*p));
        ++p;
    }
    return 1;
}

void Base::encodeAndSign(void *hdrPtr) {
    Header *hdr = (Header *)hdrPtr;
    unsigned char *payload = (unsigned char *)hdr + hdr->hdrSize;
    unsigned char *end = payload + hdr->dataSize;
    for (unsigned char *p = payload; p != end; ++p) {
        *p = (unsigned char)(~(*p));
    }
    hdr->checksum = GZIP::crc32(payload, hdr->dataSize);
}

Base *createObject(const char *name) {
    ClassInfo *info = ClassInfo::find(name);
    Base *res = 0;
    if (info != 0) {
        res = info->m_ops->create();
    }
    return res;
}

void destroyObject(Base *obj) {
    ClassInfo *info = obj->getClassInfo();
    info->m_ops->destroy(obj);
}

} /* namespace Serialize */
