#ifndef GT3_CORE_MENU_MEMORYCARD_DIALOGS_H
#define GT3_CORE_MENU_MEMORYCARD_DIALOGS_H

#include "core/menu/memorycard/layer.h"

extern "C" void attachCardLayerItem(void *self, void *item);

namespace gt2k_menu {

void copyMcMenuState(int *menu);

class MemorycardCancelItem : public MemorycardMenuItemItem {
protected:
    int m_action;

public:
    static void *operator new(unsigned int size) { return initMcMenuA(reinterpret_cast<void *>(size)); }
    static void operator delete(void *ptr) { initMcMenuB(ptr); }

    MemorycardCancelItem(PageResources *res, Object *window, const char *name, int action = 12)
        : MemorycardMenuItemItem(res, window, name), m_action(action) {}
    virtual ~MemorycardCancelItem();
};

class MemorycardMenuActionItem : public MemorycardMenuItemItem {
protected:
    MemorycardLayerMenu *m_child;

public:
    static void *operator new(unsigned int size) { return initMcMenuA(reinterpret_cast<void *>(size)); }
    static void operator delete(void *ptr) { initMcMenuB(ptr); }

    MemorycardMenuActionItem();
    MemorycardMenuActionItem(PageResources *res, Object *window, const char *name);
    virtual ~MemorycardMenuActionItem();
};

struct MemorycardOperation;

class SaveWorkingMenu : public MemorycardMenuActionItem {
protected:
    int m_newFile;
    int m_format;

public:
    SaveWorkingMenu(PageResources *res, Object *window, const char *name, int newFile = 0, int format = 0)
        : MemorycardMenuActionItem(res, window, name), m_newFile(newFile), m_format(format) {}
    virtual ~SaveWorkingMenu();
    long run(MemorycardControl *ctrl);
    static void reportFirstHalf(MemorycardOperation *operation, float value);
    static void reportSecondHalf(MemorycardOperation *operation, float value);
};

class DeleteWorkingMenu : public MemorycardMenuActionItem {
public:
    DeleteWorkingMenu(PageResources *res, Object *window, const char *name)
        : MemorycardMenuActionItem(res, window, name) {}
    virtual ~DeleteWorkingMenu();
    long run(MemorycardControl *ctrl);
};

class CopyWorkingMenu : public MemorycardMenuActionItem {
    int m_overwrite;
    int m_format;

public:
    CopyWorkingMenu(PageResources *res, Object *window, const char *name, int overwrite, int format)
        : MemorycardMenuActionItem(res, window, name), m_overwrite(overwrite), m_format(format) {}
    virtual ~CopyWorkingMenu();
    long run(MemorycardControl *ctrl);
};

class ConfirmMenu : public MemorycardLayerMenu {
public:
    ConfirmMenu(MemorycardControl *ctrl, const char *name, const char *windowName,
                const char *iconName, float x, float y, int allowCancel = 1);
    virtual ~ConfirmMenu();
};

class LoadWorkingMenu : public MemorycardMenuActionItem {
    int m_state;
public:
    LoadWorkingMenu(PageResources *res, Object *window, const char *name)
        : MemorycardMenuActionItem(res, window, name), m_state(0) {}
    virtual ~LoadWorkingMenu();
    long run(MemorycardControl *ctrl);
};

class CommentChangeWorkingMenu : public MemorycardMenuActionItem {
public:
    CommentChangeWorkingMenu(PageResources *res, Object *window, const char *name)
        : MemorycardMenuActionItem(res, window, name) {}
    virtual ~CommentChangeWorkingMenu();
    long run(MemorycardControl *ctrl);
};

} // namespace gt2k_menu

#endif
