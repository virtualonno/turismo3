#include "core/garage/course_catalog.h"

// The events and the cars they award.

CourseEvent *CourseEvent::fixup() {
    carCode = (char *)this + (int)carCode;
    return this;
}

EventGroup *EventGroup::fixup() {
    long offset = (int)events;
    name = (char *)this + (int)name;
    events = (CourseEvent **)((char *)this + offset);
    for (int i = 0; i < count; ++i) {
        offset = (int)events[i];
        events[i] = ((CourseEvent *)((char *)this + offset))->fixup();
    }
    return this;
}

template<> CatalogTable<EventGroup> *CatalogTable<EventGroup>::fixup() {
    rows = (EventGroup **)((char *)this + (int)rows);
    for (int i = 0; i < count; ++i) {
        long offset = (int)rows[i];
        rows[i] = ((EventGroup *)((char *)this + offset))->fixup();
    }
    return this;
}
