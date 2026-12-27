#ifndef GT3_CORE_MENU_MEMORYCARD_FILE_H
#define GT3_CORE_MENU_MEMORYCARD_FILE_H

#include "core/menu/plist.h"
#include "gt3/edition.h"

namespace gt2k_menu {

struct IconDrawParams;
struct MemorycardOperation;
class MemorycardGameFile;
typedef void (*GameProgress)(MemorycardOperation *, float);
extern "C" void *readSaveData(MemorycardGameFile *, int, GameProgress, void *);

class MemorycardFile : public pCell {
    friend class MemorycardSlot;
    friend class MemorycardSlots;
    friend class OverwriteMenu;
    friend class MemorycardFileList;
    friend class MemorycardFileIterator;
    friend class MemorycardFileManager;
protected:
    struct Entry {
        int index;
        unsigned char attributes[32];
        char name[33];
        void setIndex(int value) { index = value; }
#if GT3_SAVED_GAME_RESUME
        void markStale();
        int originalIndex() const;
#endif
        bool isStale() const {
#if GT3_SAVED_GAME_RESUME
            return index <= -1024;
#else
            return index == -3;
#endif
        }
    } __attribute__((aligned(8))) m_entry;
    int m_status;
    int m_ready;
    int m_visible;
    int m_retries;

public:
    MemorycardFile();
    MemorycardFile(const Entry &entry);
    MemorycardFile(const MemorycardFile &other);
    virtual ~MemorycardFile();
    char *buildFilePath(char *out) const;
    char *buildThumbnailPath(char *out) const;
    const char *getInfoName() const;
    bool mkdir(int port) const;
    bool retry();
    bool hasSpecialIndex() const;
    bool isPending() const;
    void markPending();
    bool isUnavailable() const;
    void markUnavailable();
    void resetStatus();
    // The icon hooks of a file that has no icon of its own; they do nothing.
    void releaseIcon(int skipSync);
    void drawIcon(const IconDrawParams *params);
    int status() const { return m_status; }
    void setStatus(int status) { m_status = status; }
    int countRetry() { return m_retries++; }
    Entry &entry() { return m_entry; }
    int entryIndex() const { return m_entry.index; }
    bool isEntryUnset() const { return m_entry.index == -1; }
    int isVisible() const { return m_visible; }
    virtual void clearIconLoaded();
    // Every concrete kind of file copies itself; the copies were landed as free routines.
    virtual MemorycardFile *clone() const = 0;
    virtual int isReady() const __asm__("getMcFileField5C__9gt2k_menuPCc");
    virtual void filter(int type, long firstKey, long secondKey, int category, int variant);
};

struct IconPreviewFile : MemorycardFile {
    virtual char *title();
    virtual int titleSize();
    virtual int readMetadata(int port);
    virtual int hasIcon();
    virtual void prepareIcon();
    virtual int loadIcon(int port, int flags);
    virtual void releaseIcon();
    virtual void prepareTransfer();
    virtual int write(int port, void *data, int size, int format,
                      void (*progress)(MemorycardOperation *, float), void *context);
    virtual void *read(int port, void (*progress)(MemorycardOperation *, float), void *context);
    virtual void *readDemo(void (*progress)(MemorycardOperation *, float), void *context);
};

class MemorycardPS1File : public MemorycardFile {
    char m_ps1Title[12];
public:
    MemorycardPS1File();
    MemorycardPS1File(const Entry &entry);
    virtual ~MemorycardPS1File();
    virtual MemorycardFile *clone() const __asm__("clonePS1File");
};

class MemorycardPS2File : public MemorycardFile {
    unsigned char m_iconHeader[6];
    unsigned short m_lineBreak;
public:
    MemorycardPS2File();
    MemorycardPS2File(const Entry &entry);
    virtual ~MemorycardPS2File();
    int titleLineBreak() const;
};

class MemorycardGT3File : public MemorycardPS2File {
    friend class SaveWorkingMenu;
    friend class LoadWorkingMenu;
protected:
    unsigned char m_iconData[448];
public:
    struct Metadata {
        long header;
        long settingsKey;
        long sharedKey;
        long replayKey;
        unsigned char details[52];
        int category;
        int variant;
        int flags;
    };
    struct LoadedMetadata {
        Metadata data;
        long timestamp;
    };
    MemorycardGT3File();
    MemorycardGT3File(const Entry &entry);
    virtual ~MemorycardGT3File();
    Metadata *metadata() { return &m_metadata; }
    void setMetadata(const Metadata &data);
    bool hasMetadata() const;
    virtual int isReady() const __asm__("hasMetadata__CQ29gt2k_menu17MemorycardGT3File");
    char *comment() { return reinterpret_cast<char *>(m_metadata.details + 8); }
protected:
    Metadata m_metadata;
    int m_metadataReady;
};

class MemorycardOtherPS2File : public MemorycardPS2File {
    unsigned char m_iconData[448];
    void *m_iconRef;
    int m_iconLoaded;
public:
    MemorycardOtherPS2File();
    MemorycardOtherPS2File(const Entry &entry);
    MemorycardOtherPS2File(const MemorycardOtherPS2File &other);
    virtual ~MemorycardOtherPS2File();
    virtual void clearIconLoaded() __asm__("clearMcFileChildState__9gt2k_menuPc");
    virtual MemorycardFile *clone() const
        __asm__("cloneOtherFile__9gt2k_menuPCQ29gt2k_menu22MemorycardOtherPS2File");
    void releaseIcon(int skipSync);
};

class MemorycardDamageFile : public MemorycardFile {
public:
    MemorycardDamageFile();
    MemorycardDamageFile(const Entry &entry);
    virtual ~MemorycardDamageFile();
    virtual MemorycardFile *clone() const __asm__("cloneDamageFile");
};

class MemorycardGameFile : public MemorycardGT3File {
public:
    MemorycardGameFile();
    MemorycardGameFile(const Entry &entry);
    const char *getInfoName() const;
    virtual void filter(int type, long firstKey, long secondKey, int category, int variant);
    virtual MemorycardFile *clone() const __asm__("cloneGameFile");
};

class MemorycardReplayFile : public MemorycardGT3File {
public:
    MemorycardReplayFile();
    MemorycardReplayFile(const Entry &entry);
    virtual ~MemorycardReplayFile();
    virtual MemorycardFile *clone() const __asm__("cloneReplayFile");
    const char *getInfoName() const;
    long computeId() const;
    virtual void filter(int type, long firstKey, long secondKey, int category, int variant);
};

class MemorycardBestlapReplayFile : public MemorycardGT3File {
public:
    MemorycardBestlapReplayFile();
    MemorycardBestlapReplayFile(const Entry &entry);
    virtual ~MemorycardBestlapReplayFile();
    virtual MemorycardFile *clone() const __asm__("cloneBestlapReplayFile");
    const char *getInfoName() const;
    long computeId() const;
    virtual void filter(int type, long firstKey, long secondKey, int category, int variant);
};

class MemorycardSettingFile : public MemorycardGT3File {
public:
    MemorycardSettingFile() __asm__("constructSettingCardFile");
    MemorycardSettingFile(const Entry &entry);
    virtual ~MemorycardSettingFile();
    virtual MemorycardFile *clone() const __asm__("cloneSettingFile");
    const char *getInfoName() const;
    long computeId() const;
    virtual void filter(int type, long firstKey, long secondKey, int category, int variant);
};

} // namespace gt2k_menu

#endif
