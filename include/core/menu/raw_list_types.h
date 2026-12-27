#ifndef GT3_CORE_MENU_RAW_LIST_TYPES_H
#define GT3_CORE_MENU_RAW_LIST_TYPES_H

#if defined(__GNUG__) && defined(RAW_LIST_OWNER)
#pragma interface
#endif

#ifdef RAW_LIST_OWNER
#include "gt3/compiler.h"
#endif

namespace gt2k_menu {

class RawListItem : public RawWindow {
protected:
    RawList *m_parentItem;
    RawListItem *m_previous;
    RawListItem *m_next;
    int m_fixedPosition;
    int m_fixedSize;
    int m_itemFlag;
    const char *m_selectedImage;
    int m_itemState;
    friend class RawList;

public:
    void setSelected(int selected);
    explicit RawListItem(const RawWindowParam *param);
    virtual ~RawListItem();
    virtual void setFocus(int focus);

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawListItem *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawListItem *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

#ifdef RAW_LIST_OWNER
struct RawListItemDeferred {
    static ee_u64 rawListScrollX(unsigned int param_0) __asm__("rawListScrollX__FUi");
    static ee_u64 rawListScrollY(unsigned int param_0) __asm__("rawListScrollY__FUi");
    static void setRawListScrollX(unsigned int param_0, unsigned int param_1) __asm__("setRawListScrollX__FUiUi");
    static void setRawListScrollY(unsigned int param_0, unsigned int param_1) __asm__("setRawListScrollY__FUiUi");
    static ee_u64 rawListCellWidth(unsigned int param_0) __asm__("rawListCellWidth__FUi");
    static ee_u64 rawListCellHeight(unsigned int param_0) __asm__("rawListCellHeight__FUi");
    static void setRawListVisibleCount(unsigned int param_0, unsigned int param_1)
        __asm__("setRawListVisibleCount__FUiUi");
};

inline ee_u64 RawListItemDeferred::rawListScrollX(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 496);
}

inline ee_u64 RawListItemDeferred::rawListScrollY(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 500);
}

inline void RawListItemDeferred::setRawListScrollX(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 496) = param_1;
}

inline void RawListItemDeferred::setRawListScrollY(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 500) = param_1;
}

inline ee_u64 RawListItemDeferred::rawListCellWidth(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 488);
}

inline ee_u64 RawListItemDeferred::rawListCellHeight(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 492);
}

inline void RawListItemDeferred::setRawListVisibleCount(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 508) = param_1;
}
#endif

class RawListItemFixed : public RawListItem {
public:
    explicit RawListItemFixed(const RawWindowParam *param);
    virtual ~RawListItemFixed();

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawListItemFixed *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawListItemFixed *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

class RawList : public RawListItem {
protected:
    int m_listState;
    RawListItem *m_first;
    RawListItem *m_last;
    RawListItem *m_selected;
    int m_count;
    float m_layout[2];
    RawWindow *m_viewport;
    int m_centerSelection;
    float m_startInset, m_leadingMargin, m_endInset, m_trailingMargin;
    friend void ensureSelectedVisible(RawWindow *window);
    int m_vertical;
    int m_field23c;
    int m_field240;
    int m_enabled;

public:
    int indexOf(RawListItem *item) const;
    int itemIndex(RawListItem *item) const;
    RawListItem *at(int index) const;
    void setVertical(int vertical, int update);
    void layout();
    void append(RawListItem *item, int update);
    void insert(RawListItem *item, int index, int update);
    void remove(RawListItem *item, int update);
    explicit RawList(const RawWindowParam *param);
    virtual ~RawList();
    virtual void onRawSlot10()
        __asm__("updateListAnimation__FUiUlUl");
    virtual void onRawSlot15(int state)
        __asm__("setActive__Q29gt2k_menu12RawListFocusi");
    virtual int onNotify(RawWindow *sender, int message, int arg)
        __asm__("notifyLoggerList__9gt2k_menuPQ29gt2k_menu9RawWindowT1ii");
    virtual void onRawStateChange(int focus)
        __asm__("updateFocus__Q29gt2k_menu12RawListFocusi");
    virtual void onChildAttached(RawWindow *child)
        __asm__("appendChild__Q29gt2k_menu12RawListFocusPQ29gt2k_menu9RawWindow");
    virtual void onRawSlot24(int state);
    virtual void onRawSlot25(int enabled)
        __asm__("setEnabled__Q29gt2k_menu7RawListi");
    virtual int selectPrev();
    virtual int selectNext();
    virtual int selectItem(RawListItem *item)
        __asm__("selectListItem");
    virtual int selectItemAndNotify(RawListItem *item)
        __asm__("setRawListFocusMode__FUiUi");
#ifdef GT3_RAW_LIST_VTABLE_IMPL
    virtual void onMoveSlot31()
        __asm__("moveListItem");
    virtual void selectAt(int index);
    virtual void scrollTo(int index);
#else
    void selectAt(int index);
    void scrollTo(int index);
#endif
    inline void setEnabled(int value);

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawList *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawList *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

#ifdef RAW_LIST_OWNER
struct RawListDeferred {
    static ee_u64 rawListFocusMode(unsigned int param_0) __asm__("rawListFocusMode__FUi");
    static void setRawListScrollStep(unsigned int param_0, unsigned int param_1) __asm__("setRawListScrollStep__FUiUi");
    static void setRawListScrollLimit(unsigned int param_0, unsigned int param_1) __asm__("setRawListScrollLimit__FUiUi");
    static ee_u64 rawListItemStride(unsigned int param_0) __asm__("rawListItemStride__FUi");
    static void setRawListAnimation(unsigned int param_0, unsigned int param_1) __asm__("setRawListAnimation__FUiUi");
    static void setRawListRowCount(unsigned int param_0, unsigned int param_1) __asm__("setRawListRowCount__FUiUi");
    static void setRawListColumnCount(unsigned int param_0, unsigned int param_1) __asm__("setRawListColumnCount__FUiUi");
    static void setRawListMarginLeft(unsigned int param_0, float param_1) __asm__("setRawListMarginLeft__FUif");
    static void setRawListMarginRight(unsigned int param_0, float param_1) __asm__("setRawListMarginRight__FUif");
    static void setRawListMarginTop(unsigned int param_0, float param_1) __asm__("setRawListMarginTop__FUif");
    static void setRawListMarginBottom(unsigned int param_0, float param_1) __asm__("setRawListMarginBottom__FUif");
};

inline ee_u64 RawListDeferred::rawListFocusMode(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 528);
}

inline void RawListDeferred::setRawListScrollStep(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 572) = param_1;
}

inline void RawListDeferred::setRawListScrollLimit(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 576) = param_1;
}

inline int RawList::itemIndex(RawListItem *item) const {
    return indexOf(item);
}

inline ee_u64 RawListDeferred::rawListItemStride(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 532);
}

inline void RawListDeferred::setRawListAnimation(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 516) = param_1;
}

inline void RawListDeferred::setRawListRowCount(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 544) = param_1;
}

inline void RawListDeferred::setRawListColumnCount(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 548) = param_1;
}

inline void RawListDeferred::setRawListMarginLeft(unsigned int param_0, float param_1) {
    *(float *)(unsigned char *)(param_0 + 552) = param_1;
}

inline void RawListDeferred::setRawListMarginRight(unsigned int param_0, float param_1) {
    *(float *)(unsigned char *)(param_0 + 556) = param_1;
}

inline void RawListDeferred::setRawListMarginTop(unsigned int param_0, float param_1) {
    *(float *)(unsigned char *)(param_0 + 560) = param_1;
}

inline void RawListDeferred::setRawListMarginBottom(unsigned int param_0, float param_1) {
    *(float *)(unsigned char *)(param_0 + 564) = param_1;
}

inline RawList *castToRawList(RawWindow *win) {
    return dynamic_cast<RawList *>(win);
}
#endif

class RawListFixed : public RawList {
public:
    explicit RawListFixed(const RawWindowParam *param);
    virtual ~RawListFixed();

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawListFixed *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawListFixed *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

class RawListH : public RawList {
public:
    explicit RawListH(const RawWindowParam *param);
    virtual ~RawListH();

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawListH *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawListH *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

class RawListHFixed : public RawListH {
public:
    explicit RawListHFixed(const RawWindowParam *param);
    virtual ~RawListHFixed();

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawListHFixed *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawListHFixed *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

class RawListHPos : public RawListH {
public:
    explicit RawListHPos(const RawWindowParam *param);
    virtual ~RawListHPos();

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawListHPos *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawListHPos *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

class RawListHSize : public RawListH {
public:
    explicit RawListHSize(const RawWindowParam *param);
    virtual ~RawListHSize();

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawListHSize *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawListHSize *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

class RawListV : public RawList {
public:
    explicit RawListV(const RawWindowParam *param);
    virtual ~RawListV();

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawListV *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawListV *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

class RawListVFixed : public RawListV {
public:
    explicit RawListVFixed(const RawWindowParam *param);
    virtual ~RawListVFixed();

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawListVFixed *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawListVFixed *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

class RawListVPos : public RawListV {
public:
    explicit RawListVPos(const RawWindowParam *param);
    virtual ~RawListVPos();

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawListVPos *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawListVPos *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

class RawListVSize : public RawListV {
public:
    explicit RawListVSize(const RawWindowParam *param);
    virtual ~RawListVSize();

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawListVSize *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawListVSize *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

} // namespace gt2k_menu

#endif
