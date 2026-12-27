#ifndef GT3_CORE_MENU_MEMORYCARD_ERROR_DIALOG_H
#define GT3_CORE_MENU_MEMORYCARD_ERROR_DIALOG_H

#if defined(__GNUG__) && !defined(GT3_EMIT_ERROR_DIALOG_WEAK_RTTI)
#pragma interface
#endif

#include "core/menu/memorycard/dialogs.h"

namespace gt2k_menu {

struct NoSpaceMenuState;

class MemorycardErrorDialog : public MemorycardLayerMenu {
public:
    MemorycardErrorDialog(MemorycardControl *ctrl, int x, int y, const char *opName, const char *windowName);
    virtual ~MemorycardErrorDialog() {}
};

struct MemorycardReadErrorDialog : public MemorycardErrorDialog {
    MemorycardReadErrorDialog(MemorycardControl *ctrl, int x, int y, int fileDamage, int versionError);
#ifdef GT3_EMIT_ERROR_DIALOG_WEAK_RTTI
    virtual ~MemorycardReadErrorDialog() {}
#else
    virtual ~MemorycardReadErrorDialog();
#endif
};

#ifndef GT3_EMIT_ERROR_DIALOG_WEAK_RTTI
class MemorycardWriteErrorDialog : public MemorycardErrorDialog {
public:
    static void *operator new(unsigned int size) { return initMcMenuA(reinterpret_cast<void *>(size)); }
    static void operator delete(void *ptr) { initMcMenuB(ptr); }

    MemorycardWriteErrorDialog(MemorycardControl *ctrl, int x, int y);
    virtual ~MemorycardWriteErrorDialog();
};

class NoSpaceDialog : public MemorycardLayerMenu {
    char m_text[128];

public:
    NoSpaceDialog(NoSpaceMenuState *ctrl, int x, int y, int needed);
};
#endif

} // namespace gt2k_menu

#endif
