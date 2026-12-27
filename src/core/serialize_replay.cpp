#include "core/system/serialize.h"
#include "core/system/virtual_slot.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"

namespace Serialize {

class ReplayManager {
public:
    const VirtualSlot *vtable;
    int getReplaySize() {
        const VirtualSlot &slot = vtable[11];
        return reinterpret_cast<int (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    void packReplay(void *dst) {
        const VirtualSlot &slot = vtable[12];
        reinterpret_cast<void (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, dst);
    }
    void getReplayMeta(void *out) {
        const VirtualSlot &slot = vtable[13];
        reinterpret_cast<void (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, out);
    }
    int getGhostSize() {
        const VirtualSlot &slot = vtable[17];
        return reinterpret_cast<int (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    void packGhost(void *dst) {
        const VirtualSlot &slot = vtable[18];
        reinterpret_cast<void (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, dst);
    }
    void getGhostMeta(void *out) {
        const VirtualSlot &slot = vtable[19];
        reinterpret_cast<void (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, out);
    }
    void loadGhostA(const void *buf) {
        const VirtualSlot &slot = vtable[20];
        reinterpret_cast<void (*)(void *, const void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, buf);
    }
    void loadGhostB(const void *buf) {
        const VirtualSlot &slot = vtable[21];
        reinterpret_cast<void (*)(void *, const void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, buf);
    }
};

struct ReplayContext {
    unsigned char pad[60];
    ReplayManager *mgr;
};

class ReplayData : public Base {
    static ClassInfo s_classInfo;
    static ClassOps s_classOps;
    static ReplayContext *s_context;

public:
    static void setContext(ReplayContext *context) { s_context = context; }
    static ReplayContext *getContext() { return s_context; }
    static ReplayManager *getManager() { return s_context->mgr; }

    static Base *createInstance();
    static void destroyInstance(Base *obj);

    virtual ClassInfo *getClassInfo();
    ReplayData();
    virtual ~ReplayData();
    virtual int getDataSize();
    virtual int getMajorVer();
    virtual int getMinorVer();
    virtual const void *unpackData(const void *buf, void *dst);
    virtual void *packData(void *buf);
    virtual void getMeta(void *out);
};

class GhostData : public Base {
    static ClassInfo s_classInfo;
    static ClassOps s_classOps;

public:
    static Base *createInstance();
    static void destroyInstance(Base *obj);

    virtual ClassInfo *getClassInfo();
    GhostData();
    virtual ~GhostData();
    virtual int getDataSize();
    virtual int getMajorVer();
    virtual int getMinorVer();
    virtual const void *unpackData(const void *buf, void *dst);
    virtual void *packData(void *buf);
    virtual void getMeta(void *out);
};

class TrackData : public GhostData {
    static ClassInfo s_classInfo;
    static ClassOps s_classOps;

public:
    static Base *createInstance();
    static void destroyInstance(Base *obj);

    virtual ClassInfo *getClassInfo();
    TrackData();
    virtual ~TrackData();
    virtual const void *unpackData(const void *buf, void *dst);
};

class MaxSpeed : public GhostData {
    static ClassInfo s_classInfo;
    static ClassOps s_classOps;

public:
    static Base *createInstance();
    static void destroyInstance(Base *obj);

    virtual ClassInfo *getClassInfo();
    MaxSpeed();
    virtual ~MaxSpeed();
    virtual void getMeta(void *out);
};

const char *replayDataName = "ReplayData";
static ReplayData s_replayInstance;
ClassOps ReplayData::s_classOps = { ReplayData::createInstance, ReplayData::destroyInstance };
ClassInfo ReplayData::s_classInfo("ReplayData", &s_classOps);
ReplayContext *ReplayData::s_context = 0;

const char *ghostDataName = "GhostData";
static GhostData s_ghostInstance;
ClassOps GhostData::s_classOps = { GhostData::createInstance, GhostData::destroyInstance };
ClassInfo GhostData::s_classInfo("GhostData", &s_classOps);

const char *trackDataName = "TrackData";
static TrackData s_trackInstance;
ClassOps TrackData::s_classOps = { TrackData::createInstance, TrackData::destroyInstance };
ClassInfo TrackData::s_classInfo("TrackData", &s_classOps);

const char *maxSpeedDataName = "MaxSpeed";
static MaxSpeed s_maxSpeedInstance;
ClassOps MaxSpeed::s_classOps = { MaxSpeed::createInstance, MaxSpeed::destroyInstance };
ClassInfo MaxSpeed::s_classInfo("MaxSpeed", &s_classOps);

ClassInfo *ReplayData::getClassInfo() {
    return &s_classInfo;
}

Base *ReplayData::createInstance() {
    return &s_replayInstance;
}

void ReplayData::destroyInstance(Base *) {}

ReplayData::ReplayData() {}

ReplayData::~ReplayData() {}

int ReplayData::getDataSize() {
    return ReplayData::getManager()->getReplaySize();
}

int ReplayData::getMajorVer() {
    return 4;
}

int ReplayData::getMinorVer() {
    return 0;
}

const void *ReplayData::unpackData(const void *buf, void *dst) {
    Header hdr;
    const void *origBuf = buf;
    buf = readHeader(&hdr, origBuf);
    if (checkVersion(origBuf, dst) == 2) {
        return 0;
    }
    memcpy(dst, buf, 0x41940);
    return (const char *)buf + hdr.dataSize;
}

void *ReplayData::packData(void *buf) {
    int *payload = (int *)writeHeader(buf);
    ReplayData::getManager()->packReplay(payload);
    return (char *)payload + *payload;
}

void ReplayData::getMeta(void *out) {
    *(int *)out = 2;
    ReplayData::getManager()->getReplayMeta(out);
}

ClassInfo *GhostData::getClassInfo() {
    return &s_classInfo;
}

Base *GhostData::createInstance() {
    return &s_ghostInstance;
}

void GhostData::destroyInstance(Base *) {}

GhostData::GhostData() {}

GhostData::~GhostData() {}

int GhostData::getDataSize() {
    return ReplayData::getManager()->getGhostSize();
}

int GhostData::getMajorVer() {
    return 4;
}

int GhostData::getMinorVer() {
    return 0;
}

const void *GhostData::unpackData(const void *buf, void *dst) {
    Header hdr;
    const void *origBuf = buf;
    buf = readHeader(&hdr, origBuf);
    if (checkVersion(origBuf, dst) == 2) {
        return 0;
    }
    ReplayManager *mgr = ReplayData::getManager();
    mgr->loadGhostA(buf);
    mgr->loadGhostB(buf);
    return (const char *)buf + hdr.dataSize;
}

void *GhostData::packData(void *buf) {
    int *payload = (int *)writeHeader(buf);
    ReplayData::getManager()->packGhost(payload);
    return (char *)payload + *payload;
}

void GhostData::getMeta(void *out) {
    *(int *)out = 3;
    ReplayData::getManager()->getGhostMeta(out);
}

ClassInfo *TrackData::getClassInfo() {
    return &s_classInfo;
}

Base *TrackData::createInstance() {
    return &s_trackInstance;
}

void TrackData::destroyInstance(Base *) {}

TrackData::TrackData() {}

TrackData::~TrackData() {}

const void *TrackData::unpackData(const void *buf, void *dst) {
    Header hdr;
    const void *origBuf = buf;
    buf = readHeader(&hdr, origBuf);
    if (checkVersion(origBuf, dst) == 2) {
        return 0;
    }
    memcpy(dst, buf, 0x41940);
    return (const char *)buf + hdr.dataSize;
}

ClassInfo *MaxSpeed::getClassInfo() {
    return &s_classInfo;
}

Base *MaxSpeed::createInstance() {
    return &s_maxSpeedInstance;
}

void MaxSpeed::destroyInstance(Base *) {}

MaxSpeed::MaxSpeed() {}

MaxSpeed::~MaxSpeed() {}

void MaxSpeed::getMeta(void *out) {
    ReplayData::getManager()->getGhostMeta(out);
}

void setReplayContext(ReplayContext *context) {
    ReplayData::setContext(context);
}

} /* namespace Serialize */
