#ifndef GT3_CORE_MENU_WIDGET_RECORD_H
#define GT3_CORE_MENU_WIDGET_RECORD_H

#include "core/menu/page_resources.h"
#include "gt3/edition.h"

#if !GT3_LOCALIZED_TEXT
#define GT3_SELECT_LOCALIZED_RECORD(jpRecord, exportRecord) jpRecord
#else
#define GT3_SELECT_LOCALIZED_RECORD(jpRecord, exportRecord) exportRecord
#endif

namespace gt2k_menu {

// Page scripts name a record to place a widget. Its first field is the widget's factory,
// which receives the page, its resources and the layout node, then the other fields:
// callbacks or plain numbers, as that factory expects.
struct WidgetRecord : PageRecord {
    template<class Factory>
    WidgetRecord(const char *key, Factory create) {
        name = key;
        fields[0] = reinterpret_cast<int>(create);
        fields[1] = 0;
        fields[2] = 0;
        fields[3] = 0;
        fields[4] = 0;
    }

    template<class Factory, class Callback>
    WidgetRecord(const char *key, Factory create, Callback callback) {
        name = key;
        fields[0] = reinterpret_cast<int>(create);
        fields[1] = (int)callback;
        fields[2] = 0;
        fields[3] = 0;
        fields[4] = 0;
    }

    template<class Factory, class First, class Second>
    WidgetRecord(const char *key, Factory create, First first, Second second, int third = 0) {
        name = key;
        fields[0] = reinterpret_cast<int>(create);
        fields[1] = (int)first;
        fields[2] = (int)second;
        fields[3] = third;
        fields[4] = 0;
    }
};

} // namespace gt2k_menu

#endif
