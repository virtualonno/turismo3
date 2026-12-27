#ifndef GT3_CORE_MENU_MEMORYCARD_DEMO_FILE_MANAGER_H
#define GT3_CORE_MENU_MEMORYCARD_DEMO_FILE_MANAGER_H

#include "gt3/edition.h"

#include "core/menu/memorycard/file_manager.h"

namespace gt2k_menu {

// Lists the bundled demo replays through the same interface as a card directory.
class MemorycardDemoFileManager : public MemorycardFileManagerBase {
    MemorycardGT3File **m_files;
    int m_count;

public:
    virtual ~MemorycardDemoFileManager();
    virtual int port() const;
    virtual int fileCount() const;
    virtual MemorycardFile *fileAt(int index);
    int load();
    int countUnlockedDemos();
    const char *getUnlockedDemoName(int index);
};

// The demo list unit's copies of the defaults that MemorycardFileManagerBase
// defines inline, in the order the compiler emitted them. The dispatch tables
// use the identical copies from the card file manager's unit.
struct DemoFileManagerDefaults {
    int pageSize() const;
    void setType(int type);
    void filterFiles();
    void setScanMode(int mode);
    void refresh(int mode);
    int pollIdle();
    int pollScan();
    void *buffer() const;
    void closeBuffer();
    void openBuffer();
    void setVariant(int variant);
    void setCategory(int category);
    void setSecondKey(long key);
    void setFirstKey(long key);
    void setPendingIndex(int index);
    void setPendingEnd(int end);
    void setPendingStart(int start);
    int pollResult();
    void clearResult();
#if GT3_SAVED_GAME_RESUME
    int updateDirectory();
#endif
    int buildDirectory();
    void requestIdle();
    void resetScan();
    int result() const;
    int phase() const;
    int status() const;
    int isPS2Card() const;
    int port() const;
};

} // namespace gt2k_menu

#endif
