#ifndef GT3_CORE_MENU_MEMORYCARD_FILE_H
#define GT3_CORE_MENU_MEMORYCARD_FILE_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/menu/plist.h"
#include "core/menu/memorycard/icon_sys.h"
#include "gt3/edition.h"

namespace gt2k_menu {

struct IconDrawParams;
struct MemorycardOperation;
typedef void (*GameProgress)(MemorycardOperation *, float);

class MemorycardFile : public Cell<MemorycardFile> {
    friend class MemorycardSlot;
    friend class MemorycardSlots;
    friend class OverwriteMenu;
    friend class MemorycardFileList;
    friend class MemorycardFileIterator;
    friend class MemorycardFileManager;
public:
    struct Entry {
        int index;
        unsigned char attributes[32];
        char name[33];
        void setIndex(int value);
#if GT3_SAVED_GAME_RESUME
        void markStale();
        int originalIndex() const;
#endif
    } __attribute__((aligned(8)));

protected:
    Entry m_entry;
    int m_status;
    bool m_ready;
    bool m_visible;
    int m_retries;

public:
    MemorycardFile();
    MemorycardFile(const Entry &entry);
    MemorycardFile(const MemorycardFile &other);
    virtual ~MemorycardFile();
    char *buildFilePath(char *out) const;
    char *buildThumbnailPath(char *out) const;
    bool mkdir(int port) const;
    int countRetry();
    void setStatus(int status);
    virtual void clearIconLoaded() {}
    int entryIndex() const { return m_entry.index; }
    Entry &entry() { return m_entry; }
    int status() const { return m_status; }
    void resetStatus() { m_status = -1; }
    void markUnavailable() { m_status = -2; }
    bool isUnavailable() const { return m_status == -2; }
    void markPending() { m_status = -3; }
    bool isPending() const { return m_status == -3; }
    virtual MemorycardFile *clone() const = 0;
    virtual int isReady() const { return m_ready; }
    bool isEntryUnset() const { return m_entry.index == -1; }
    bool hasSpecialIndex() const { return m_entry.index == -2; }
    int isVisible() const { return m_visible; }
    virtual void filter(int type, long firstKey, long secondKey, int category, int variant);
    virtual char *title() = 0;
    virtual int titleSize() const = 0;
    virtual int readMetadata(int port) = 0;
    virtual int iconLoaded() const { return 1; }
    virtual int hasIcon() const { return 0; }
    virtual int loadIcon(int port, int variant) { return 1; }
    virtual void releaseIcon(int skipSync) {}
    virtual void drawIcon(const IconDrawParams *params) {}
    virtual int write(int port, void *data, int size, int format, GameProgress progress, void *context) { return 1; }
    virtual void *read(int port, GameProgress progress, void *context) { return 0; }
    virtual void *readDemo(GameProgress progress, void *context) { return 0; }
    virtual const char *getInfoName() const;
    bool retry() { return m_retries++ < 5; }
};

typedef MemorycardFile IconPreviewFile;

class MemorycardPS1File : public MemorycardFile {
    // The low digit of display counts the 16x16 four-bit icon frames.
    struct Header {
        char magic[2];
        unsigned char display, blocks;
        char title[64];
        int titleEnd;
        unsigned char headerExtension[24];
        unsigned short palette[16];
        unsigned char frames[3][128];
    } m_header __attribute__((aligned(16)));
public:
    MemorycardPS1File();
    MemorycardPS1File(const Entry &entry);
    virtual MemorycardFile *clone() const { return new MemorycardPS1File(*this); }
    virtual char *title() { return m_header.title; }
    virtual int titleSize() const { return 64; }
    virtual int readMetadata(int port);
    virtual void drawIcon(const IconDrawParams *params);
};

class MemorycardPS2File : public MemorycardFile {
protected:
    CardIconSys m_icon;
    void compactTitle();
public:
    MemorycardPS2File();
    MemorycardPS2File(const Entry &entry);
    MemorycardPS2File(const MemorycardPS2File &other);
    virtual char *title() { return m_icon.title; }
    virtual int titleSize() const;
    virtual int readMetadata(int port);
    void setTitle(const char *text);
    int writeIconSys(int port);
    int writeIconModels(int port, const char **sources);
};

class MemorycardOtherPS2File : public MemorycardPS2File {
    IconModel *m_iconRef;
    int m_iconLoaded;
public:
    MemorycardOtherPS2File();
    MemorycardOtherPS2File(const Entry &entry);
    MemorycardOtherPS2File(const MemorycardOtherPS2File &other);
    virtual ~MemorycardOtherPS2File();
    virtual void clearIconLoaded();
    virtual MemorycardFile *clone() const { return new MemorycardOtherPS2File(*this); }
    virtual int iconLoaded() const { return m_iconLoaded; }
    virtual int hasIcon() const { return m_iconRef != 0; }
    virtual int loadIcon(int port, int variant);
    virtual void releaseIcon(int skipSync);
    virtual void drawIcon(const IconDrawParams *params);
};

class MemorycardDamageFile : public MemorycardFile {
public:
    MemorycardDamageFile();
    MemorycardDamageFile(const Entry &entry);
    virtual MemorycardFile *clone() const { return new MemorycardDamageFile(*this); }
    virtual char *title();
    virtual int titleSize() const { return 64; }
    virtual int readMetadata(int port) { m_ready = 1; return 1; }
    virtual void drawIcon(const IconDrawParams *params);
};

class MemorycardDummyFile : public MemorycardFile {
public:
    MemorycardDummyFile();
    virtual MemorycardFile *clone() const { return new MemorycardDummyFile(*this); }
    virtual char *title();
    virtual int titleSize() const { return 32; }
    virtual int readMetadata(int port) { return 1; }
    virtual void drawIcon(const IconDrawParams *params);
    virtual const char *getInfoName() const;
};

#if GT3_SAVED_GAME_RESUME
class MemorycardDeletedFile : public MemorycardDummyFile {
public:
    virtual void drawIcon(const IconDrawParams *params);
};
#endif

class MemorycardGT3File : public MemorycardPS2File {
    friend class SaveWorkingMenu;
    friend class LoadWorkingMenu;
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
    virtual int isReady() const { return m_ready && m_metadataReady; }
    Metadata *metadata() { return &m_metadata; }
    void setMetadata(const Metadata &data) { m_metadata = data; }
    char *comment();
    virtual int readMetadata(int port);
    virtual void *read(int port, GameProgress progress, void *context);
    virtual void *readDemo(GameProgress progress, void *context);
    virtual const char **iconModels() = 0;
    virtual long computeId() const = 0;
protected:
    int chooseName(int port, signed char type);
    int writeCardFile(int port, void *data, int size, signed char type, int format,
                      GameProgress progress, void *arg, int generateName);
    Metadata m_metadata;
    int m_metadataReady;
};

class MemorycardGameFile : public MemorycardGT3File {
public:
    MemorycardGameFile();
    MemorycardGameFile(const Entry &entry);
    virtual MemorycardFile *clone() const { return new MemorycardGameFile(*this); }
    virtual void drawIcon(const IconDrawParams *params);
    virtual const char *getInfoName() const;
    virtual const char **iconModels();
    virtual int write(int port, void *data, int size, int format, GameProgress progress, void *context);
    virtual long computeId() const;
    virtual void filter(int type, long firstKey, long secondKey, int category, int variant);
};

class MemorycardReplayFile : public MemorycardGT3File {
public:
    MemorycardReplayFile();
    MemorycardReplayFile(const Entry &entry);
    virtual MemorycardFile *clone() const { return new MemorycardReplayFile(*this); }
    virtual void drawIcon(const IconDrawParams *params);
    virtual const char *getInfoName() const;
    virtual const char **iconModels();
    virtual int write(int port, void *data, int size, int format, GameProgress progress, void *context);
    virtual long computeId() const;
    virtual void filter(int type, long firstKey, long secondKey, int category, int variant);
};

class MemorycardBestlapReplayFile : public MemorycardGT3File {
public:
    MemorycardBestlapReplayFile();
    MemorycardBestlapReplayFile(const Entry &entry);
    virtual MemorycardFile *clone() const { return new MemorycardBestlapReplayFile(*this); }
    virtual void drawIcon(const IconDrawParams *params);
    virtual const char *getInfoName() const;
    virtual const char **iconModels();
    virtual int write(int port, void *data, int size, int format, GameProgress progress, void *context);
    virtual long computeId() const;
    virtual void filter(int type, long firstKey, long secondKey, int category, int variant);
};

class MemorycardSettingFile : public MemorycardGT3File {
public:
    MemorycardSettingFile();
    MemorycardSettingFile(const Entry &entry);
    virtual MemorycardFile *clone() const { return new MemorycardSettingFile(*this); }
    virtual void drawIcon(const IconDrawParams *params);
    virtual const char *getInfoName() const;
    virtual const char **iconModels();
    virtual int write(int port, void *data, int size, int format, GameProgress progress, void *context);
    virtual long computeId() const;
    virtual void filter(int type, long firstKey, long secondKey, int category, int variant);
};

} // namespace gt2k_menu

#include "core/menu/memorycard/file_access.h"

#endif
