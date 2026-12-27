#ifndef CORE_SYSTEM_SERIALIZE_H
#define CORE_SYSTEM_SERIALIZE_H

extern "C" {
int strcmp(const char *a, const char *b);
void *memset(void *s, int c, unsigned int n);
void *memcpy(void *dst, const void *src, unsigned int n);
char *strcpy(char *dst, const char *src);
}

namespace Serialize {

class Base;

struct ClassOps {
    Base *(*create)();
    void (*destroy)(Base *);
};

class ClassInfo {
public:
    ClassInfo *m_next;
    const char *m_name;
    const ClassOps *m_ops;

    static ClassInfo *s_head;

    static ClassInfo *find(const char *name);
    ClassInfo(const char *name, const ClassOps *ops);
    ~ClassInfo();
};

struct Header {
    int hdrSize;
    int dataSize;
    unsigned short minorVer;
    unsigned short majorVer;
    unsigned int checksum;
};

struct PackedHeader {
    int hdrSize;
    int dataSize;
    unsigned short minorVer;
    unsigned short majorVer;
    unsigned int checksum;
} __attribute__((packed));

class Base {
public:
    static ClassInfo s_classInfo;
    static ClassOps s_classOps;

    static Base *createInstance();
    static void destroyInstance(Base *obj);

    virtual ClassInfo *getClassInfo();
    Base();
    virtual ~Base();
    virtual int getDataSize() = 0;
    virtual int getMajorVer() = 0;
    virtual int getMinorVer() = 0;
    virtual int checkVersion(const void *buf, void *dst);
    virtual const void *unpackData(const void *buf, void *dst) = 0;
    virtual void *packData(void *buf) = 0;
    virtual void getMeta(void *out) = 0;

    int getAlignedSize();
    int getHeaderSize();
    void *writeHeader(void *buf);
    const void *readHeader(Header *out, const void *buf);
    const void *unpack(void *buf, void *dst);
    void *pack(void *buf);
    int verifyAndDecode(void *buf);
    void encodeAndSign(void *buf);
};

/* Names the replay classes register under, for createObject. */
extern const char *replayDataName;
extern const char *ghostDataName;
extern const char *trackDataName;
extern const char *maxSpeedDataName;

Base *createObject(const char *name);
void destroyObject(Base *obj);

} /* namespace Serialize */

#endif /* CORE_SYSTEM_SERIALIZE_H */
