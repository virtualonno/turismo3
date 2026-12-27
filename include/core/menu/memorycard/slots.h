#ifndef GT3_CORE_MENU_MEMORYCARD_SLOTS_H
#define GT3_CORE_MENU_MEMORYCARD_SLOTS_H

namespace gt2k_menu {

class MemorycardControl;
class MemorycardFile;
class MemorycardOperationMenu;
struct MemorycardScreen;
struct MemorycardLayout;
class MemorycardFileManagerBase;

// The page's buttons as the card view reads them.
struct MemorycardButtons {
    unsigned char state[200];
    int up;
    int down;
    int left;
    int right;
    unsigned char otherButtons[232 - 216];
    int confirm;
    int cancel;
};

class MemorycardSlot {
public:
    MemorycardFileManagerBase *m_manager;
    int m_index;
    int m_selection;
    int m_active;
    unsigned char m_scroll[16];
    int m_wrap;

    MemorycardFile *fileAt(int index);
    int isVisible(int index);
    int entryCount() const;
    int isPastPage(int index, int page) const;
    int lastPage() const;
    void resetSelection() {
        m_index = 0;
        m_selection = 0;
        m_active = 0;
        *reinterpret_cast<int *>(m_scroll) = 0;
    }
    void setPage(int page);
    void setSelection(int index);
    MemorycardFileManagerBase *getManager() const;
    void update();
    int row() const;
    int column() const;
    void selectRow(int row);
    void setPaused(int paused) { *reinterpret_cast<int *>(m_scroll) = paused; }
    void setCovered(int covered) { *reinterpret_cast<int *>(m_scroll + 8) = covered; }
};

class MemorycardSlots {
public:
    MemorycardControl *m_control;
    MemorycardButtons *m_buttons;
    MemorycardSlot m_first;
    MemorycardSlot m_second;
    int m_state;
    int m_current;
    union {
        int m_event;
        MemorycardOperationMenu *m_opMenu;
    };
    int m_needsRefresh;
    float m_opX;
    float m_opY;
    int m_slotCount;

    MemorycardControl *control() const;
    MemorycardScreen *screen();
    const MemorycardScreen *screen() const;
    MemorycardLayout *layout();
    MemorycardFile *selectedFile();
    int currentPort();
    int takeEvent();
    void resetSelection() {
        m_current = -1;
        m_first.resetSelection();
        m_second.resetSelection();
    }
    void bindManagers(MemorycardFileManagerBase *first, MemorycardFileManagerBase *second) {
        m_first.m_manager = first;
        m_second.m_manager = second;
        if (first == second) m_slotCount = 1;
    }
    void setWrap(int wrap);
    void select(int slot);
    MemorycardSlot *current();
    MemorycardSlot *first() { return &m_first; }
    MemorycardSlot *second() { return &m_second; }
    MemorycardSlot *slot(int port) { return !port ? &m_first : &m_second; }
    void getSlotRect(float *x, float *y, float *w, float *h);
    void openOperationMenu(int reusePos);
    void refreshView();
};

} // namespace gt2k_menu

#endif
