#ifndef GT3_CORE_MENU_MEMORYCARD_OPERATION_H
#define GT3_CORE_MENU_MEMORYCARD_OPERATION_H

#include "gt3/edition.h"

#include "core/menu/memorycard/control.h"
#include "core/menu/memorycard/dialogs.h"
#include <string.h>

namespace gt2k_menu {

#ifndef GT3_CORE_MENU_MEMORYCARD_FILE_CELL_TYPE_H
extern template class Cell<MemorycardFile>;
#endif

// Centre of the confirmation dialogs, set when an operation menu is laid out.
extern float confirmDialogX;
extern float confirmDialogY;

struct MemorycardOperation {
    enum Mode { Save, Overwrite, ChangeComment };

    // Two file managers, each 0x68 bytes smaller in the Japanese build.
#if !GT3_SAVED_GAME_RESUME
    unsigned char workspace[0x30694];
#else
    unsigned char workspace[0x30764];
#endif
    float previousProgress;
    float progress;
    unsigned char parameters[12];
    Mode mode;

    void updateProgress(float value) {
        previousProgress = progress;
        progress = value;
    }
};

/* An item that opens the comment keyboard; reopened while editing, it resumes there. */
class CommentMenu : public MemorycardMenuActionItem {
protected:
    int m_editing;
    int m_timer;

public:
    CommentMenu(PageResources *res, Object *window, const char *name, int editing)
        : MemorycardMenuActionItem(res, window, name), m_editing(editing), m_timer(0) {}
    virtual ~CommentMenu();
    int isEditing() const { return m_editing; }
};

class LoadMenu : public MemorycardMenuActionItem {
public:
    LoadMenu(PageResources *res, Object *window, const char *name) : MemorycardMenuActionItem(res, window, name) {}
    virtual ~LoadMenu();
    long openConfirm(MemorycardControl *ctrl);
};

class SaveMenu : public CommentMenu {
    int checkSpace(MemorycardControl *ctrl, int &format);
public:
    SaveMenu(PageResources *res, Object *window, const char *name, int editing = 0)
        : CommentMenu(res, window, name, editing) {}
    virtual ~SaveMenu();
    long openConfirm(MemorycardControl *ctrl);
    void configure(MemorycardOperation *operation);
};

class CopyMenu : public MemorycardMenuActionItem {
    int m_enabled;
public:
    CopyMenu(PageResources *res, Object *window, const char *name)
        : MemorycardMenuActionItem(res, window, name), m_enabled(1) {}
    virtual ~CopyMenu();
};

class DeleteMenu : public MemorycardMenuActionItem {
public:
    DeleteMenu(PageResources *res, Object *window, const char *name) : MemorycardMenuActionItem(res, window, name) {}
    virtual ~DeleteMenu();
    virtual int isSelectable(MemorycardControl *control) const;
};

class MemorycardSlotMenu : public MemorycardLayerMenuItem {
    void showReadError(MemorycardControl *ctrl, int fileDamage);
    void showNoSpace(MemorycardControl *ctrl, int need);
    void openLoadConfirm(MemorycardControl *ctrl);
    void openSaveConfirm(MemorycardControl *ctrl);
public:
    long openConfirm(MemorycardControl *ctrl);
    virtual ~MemorycardSlotMenu();
    virtual int isSelectable(MemorycardControl *control) const;
};

class OverwriteMenu : public CommentMenu {
    int m_available;
public:
    OverwriteMenu(PageResources *res, Object *window, const char *name, int editing = 0)
        : CommentMenu(res, window, name, editing), m_available(1) {}
    long openConfirm(MemorycardControl *ctrl);
    virtual ~OverwriteMenu();
    virtual int isSelectable(MemorycardControl *control) const;
    void checkSelection(MemorycardControl *control);
    void configure(MemorycardOperation *operation);
};

class CommentChangeMenu : public CommentMenu {
public:
    // Editing resumes only if the player had changed the file's comment.
    CommentChangeMenu(PageResources *res, Object *window, const char *name, int editing = 0,
                      MemorycardControl *control = 0)
        : CommentMenu(res, window, name, editing) {
        if (editing) {
            MemorycardGT3File *file = dynamic_cast<MemorycardGT3File *>(control->selectedFile());
            if (!file || !strcmp(file->comment(), control->commentBuffer())) m_editing = 0;
        }
    }
    virtual ~CommentChangeMenu();
    long openConfirm(MemorycardControl *ctrl);
    void configure(MemorycardOperation *operation);
};

class MemorycardOperationMenu : public MemorycardLayerMenu {
    float m_offsetX;
    float m_offsetY;
public:
    MemorycardOperationMenu(MemorycardControl *control, int op, int resume);
    virtual ~MemorycardOperationMenu();
    float offsetX() const { return m_offsetX; }
    float offsetY() const { return m_offsetY; }
    static void reportProgress(MemorycardOperation *operation, float value);
};

class WorkingMenu : public MemorycardMenuActionItem {
    int m_port;
    int m_autoClose;
    int m_formatted;
public:
    WorkingMenu(PageResources *res, Object *window, const char *name, int port, int formatted, int autoClose = 0)
        : MemorycardMenuActionItem(res, window, name), m_port(port), m_autoClose(autoClose), m_formatted(formatted) {}
    virtual ~WorkingMenu();
    long run(MemorycardControl *ctrl);
    static void reportProgress(MemorycardOperation *operation, float value);
};

} // namespace gt2k_menu

#endif
