#ifndef GT3_CORE_MENU_EVENT_STATUS_OBJECT_H
#define GT3_CORE_MENU_EVENT_STATUS_OBJECT_H

#include "core/menu/object.h"

namespace gt2k_menu {

struct EventEntry;

/* The round marks of a championship, with the current round framed. */
class EventStatusObject : public Item {
    const char *m_courseName;
    int m_startIndex;
    int m_endIndex;
    int m_count;
    int m_isReverse;
    Item *m_marks[6];
    Item *m_frame;
    Item *m_frameArrow;

public:
    EventStatusObject(int data, const char *courseName, const void *arg);
    virtual ~EventStatusObject();
    virtual void onUpdate();
    virtual void onDraw();
};

struct EventStatusButtonObject : Transitive {
    EventEntry *entry;
    Item *mark;
    Item *category;
    EventStatusButtonObject(void *rect, EventEntry *button, void *resources);
    virtual ~EventStatusButtonObject();
    virtual void onUpdate();
    virtual void onDraw();
};

} // namespace gt2k_menu

#endif
