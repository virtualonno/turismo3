#ifndef GT3_CORE_MENU_MESSAGE_CATALOG_H
#define GT3_CORE_MENU_MESSAGE_CATALOG_H

// A catalog of display texts with parallel key and translation tables. Each one
// is a static object that links itself into the list at startup, and a language
// change replaces its translations in place.
class GT2KRealTimeText {
public:
    GT2KRealTimeText(const char *name, const char **keys, const char **translations, int count);
    virtual ~GT2KRealTimeText();

    GT2KRealTimeText *next;
    const char *name;
    const char **keys, **translations;
    int count;
};

// Every text group has a message class in a namespace of its own. The file with
// the group's keys and texts defines the class and its one catalog object.
namespace GT2KMSGGTMODE {
class Message : public GT2KRealTimeText {
public:
    Message();
    virtual ~Message();
};
}

namespace GT2KMSGSETTING {
class Message : public GT2KRealTimeText {
public:
    Message();
    virtual ~Message();
};
}

namespace GT2KMSGPRIZE_RT_MSG {
class Message : public GT2KRealTimeText {
public:
    Message();
    virtual ~Message();
};
}

namespace GT2KMSGSHORTMENU {
class Message : public GT2KRealTimeText {
public:
    Message();
    virtual ~Message();
};
}

namespace GT2KMSGMEMORYCARDTEXT {
class Message : public GT2KRealTimeText {
public:
    Message();
    virtual ~Message();
};
}

namespace GT2KMSGRACEDISPLAY {
class Message : public GT2KRealTimeText {
public:
    Message();
    virtual ~Message();
};
}

namespace GT2KMSGRACEMSG {
class Message : public GT2KRealTimeText {
public:
    Message();
    virtual ~Message();
};
}

namespace GT2KMSGRACEMENUTEXT {
class Message : public GT2KRealTimeText {
public:
    Message();
    virtual ~Message();
};
}

namespace GT2KMSGDATABASEPARTS {
class Message : public GT2KRealTimeText {
public:
    Message();
    virtual ~Message();
};
}

namespace GT2KMSGDATABASERACECATEGORY {
class Message : public GT2KRealTimeText {
public:
    Message();
    virtual ~Message();
};
}

struct RealTimeTextEntry {
    const char *key;
    int offset;
};

// text/realtime.dat: sorted keys, then one block of translations for each language.
struct RealTimeTextHeader {
    unsigned int magic;
    unsigned int version;
    char *textBase;
    int entryCount;
    int languageStride;
    RealTimeTextEntry entries[1];
};

extern RealTimeTextHeader *g_realTimeText;

#endif
