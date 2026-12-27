#ifndef GT3_CORE_MENU_MEMORYCARD_DIALOG_TYPES_H
#define GT3_CORE_MENU_MEMORYCARD_DIALOG_TYPES_H

namespace gt2k_menu {

#ifndef GT3_CORE_MENU_MEMORYCARD_ERROR_DIALOG_H
class MemorycardReadErrorDialog {
public:
    virtual ~MemorycardReadErrorDialog() {}
};
#endif

class MemorycardWriteErrorDialog {
public:
    virtual ~MemorycardWriteErrorDialog() {}
};

class MemorycardNoSpaceDialog {
public:
    virtual ~MemorycardNoSpaceDialog() {}
};

class MemorycardWriteProtectDialog {
public:
    virtual ~MemorycardWriteProtectDialog() {}
};

} // namespace gt2k_menu

#endif
