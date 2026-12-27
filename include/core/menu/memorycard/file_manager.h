#ifndef GT3_CORE_MENU_MEMORYCARD_FILE_MANAGER_H
#define GT3_CORE_MENU_MEMORYCARD_FILE_MANAGER_H

#include "gt3/edition.h"

#include "core/menu/memorycard/file_list.h"
#include "core/menu/memorycard/directory_cache.h"

namespace gt2k_menu {

class MemorycardDummyFile : public MemorycardFile {
public:
    virtual ~MemorycardDummyFile();
    virtual MemorycardFile *clone() const __asm__("cloneDummyFile");
};
#if GT3_SAVED_GAME_RESUME
class MemorycardDeletedFile : public MemorycardDummyFile {
public:
    virtual ~MemorycardDeletedFile();
};
#endif

// Only the two list accessors are pure. The other slots have inline defaults that
// describe an idle card with nothing to scan, which the demo list keeps.
class MemorycardFileManagerBase {
public:
#ifdef GT3_EMIT_MEMORYCARD_MANAGER_BASE_RTTI
    virtual ~MemorycardFileManagerBase() {}
    virtual int port() const { return -1; }
    virtual int fileCount() const = 0;
    virtual MemorycardFile *fileAt(int index) = 0;
    virtual bool isPS2Card() const { return false; }
    virtual int status() const { return 0; }
    virtual int phase() const { return 0; }
    virtual int result() const { return 0; }
    virtual void resetScan() {}
    virtual void requestIdle() {}
    virtual int buildDirectory() { return 0; }
#if GT3_SAVED_GAME_RESUME
    virtual int updateDirectory() { return 0; }
#endif
    virtual void clearResult() {}
    virtual int pollResult() { return 0; }
    virtual void setPendingStart(int) {}
    virtual void setPendingEnd(int) {}
    virtual void setPendingIndex(int) {}
    virtual void setFirstKey(long) {}
    virtual void setSecondKey(long) {}
    virtual void setCategory(int) {}
    virtual void setVariant(int) {}
    virtual void openBuffer() {}
    virtual void closeBuffer() {}
    virtual void *buffer() const { return 0; }
    virtual bool pollScan() { return false; }
    virtual bool pollIdle() { return false; }
    virtual void refresh(int) {}
    virtual void setScanMode(int) {}
    virtual void filterFiles() {}
    virtual void setType(int) {}
    virtual int pageSize() const { return 0; }
#else
    virtual ~MemorycardFileManagerBase();
    virtual int port() const;
    virtual int fileCount() const = 0;
    virtual MemorycardFile *fileAt(int index) = 0;
    virtual bool isPS2Card() const;
    virtual int status() const;
    virtual int phase() const;
    virtual int result() const;
    virtual void resetScan();
    virtual void requestIdle();
    virtual int buildDirectory();
#if GT3_SAVED_GAME_RESUME
    virtual int updateDirectory();
#endif
    virtual void clearResult();
    virtual int pollResult();
    virtual void setPendingStart(int start);
    virtual void setPendingEnd(int end);
    virtual void setPendingIndex(int index);
    virtual void setFirstKey(long key);
    virtual void setSecondKey(long key);
    virtual void setCategory(int category);
    virtual void setVariant(int variant);
    virtual void openBuffer();
    virtual void closeBuffer();
    virtual void *buffer() const;
    virtual bool pollScan();
    virtual bool pollIdle();
    virtual void refresh(int mode);
    virtual void setScanMode(int mode);
    virtual void filterFiles();
    virtual void setType(int type);
    virtual int pageSize() const;
#endif
};

class MemorycardFileManager : public MemorycardFileManagerBase {
    friend int finalizeDirectoryScan(MemorycardFileManager *manager);
    int m_scanState;
    struct Record {
        int index;
        int flags;
        union { int key; long sortKey; };
    } m_records[4000];
    MemorycardDirectoryCache m_directory;
    MemorycardFileList m_files;
    MemorycardDummyFile m_dummy;
#if GT3_SAVED_GAME_RESUME
    MemorycardDeletedFile m_deleted;
#endif
    int m_port;
    int m_total;
    int m_count;
    int m_scanMode;
    int m_limit;
    int m_type;
    long m_firstKey;
    long m_secondKey;
    int m_category;
    int m_variant;
    int m_result;
    int m_phase;
    int m_scanFlags;
    int m_scanEnabled;
    int m_scanOffset;
    int m_cursor;
    int m_firstVisible;
    int m_visibleCount;
    int m_pendingStart;
    int m_pendingEnd;
    int m_pendingIndex;
    void *m_buffer;
    struct State {
        int value;
        operator int() const { return value; }
    } m_state;
    int m_waitForScan;
    int m_waitForUpdate;
    int m_waitForIdle;

public:
    virtual ~MemorycardFileManager();
    virtual MemorycardFile *fileAt(int index);
    void setPort(int port);
    void setScanMode(int mode);
#if GT3_SAVED_GAME_RESUME
    bool rescanDirectory();
    int findKey(int key) const;
#endif
    int findIndex(int index) const;
    int distanceFromView(int position) const;
    int scoreFile(MemorycardFile *file);
    static int scoreCallback(void *context, MemorycardFile *file);
    void installScoring();
    void releaseIcons(int skipSync);
    void changeSearch(int filter);
    void resetDirectory();
    bool scanDirectory();
    int scanEntry(int index);
    bool isIdle() const;
    bool pollScan();
    bool pollIdle();
    bool pollUpdate();
    void setType(int type);
    void setFirstKey(long key);
    void setSecondKey(long key);
    void setCategory(int category);
    void setVariant(int variant);
    void setPendingIndex(int index);
    void setPendingEnd(int end);
    void setPendingStart(int start);
    void clearResult();
    void requestIdle();
    void stepDirectoryScan();
    void runDirectoryWorker();

    // The values the port, fileCount, status, phase, result and buffer slots report.
    int cardPort() const { return m_port; }
    int listedFiles() const { return m_count; }
    int scanStatus() const { return m_scanEnabled; }
    int scanPhase() const { return m_phase; }
    int scanResult() const { return m_scanOffset; }
    void *listBuffer() const { return m_buffer; }
};

} // namespace gt2k_menu

#endif
