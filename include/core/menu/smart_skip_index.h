#ifndef GT3_CORE_MENU_SMART_SKIP_INDEX_H
#define GT3_CORE_MENU_SMART_SKIP_INDEX_H

#include "core/menu/smart_index.h"

namespace gt2k_menu {

class SmartSkipIndex : public SmartIndexT<int> {
protected:
    void *m_context;

public:
    explicit SmartSkipIndex(void *context) : m_context(context) {}

    virtual int getValue() const;
    virtual int getRange() const;
    virtual bool move(int delta);
};

class SmartCourseIndex : public SmartSkipIndex {
public:
    explicit SmartCourseIndex(void *context) : SmartSkipIndex(context) {}

    virtual int isValid(int index) const;
};

class SmartCarIndex : public SmartSkipIndex {
protected:
    bool m_secondPlayer;

public:
    SmartCarIndex(void *context, bool secondPlayer);

    virtual int isValid(int index) const;
};

} // namespace gt2k_menu

#endif
