#include "core/menu/message_catalog.h"

const char *RaceMsgKeys[2] = { "SessionBest", 0 };
const char *RaceMsgTranslations[2] = { "SESSION BEST", 0 };

namespace GT2KMSGRACEMSG {

Message::Message() : GT2KRealTimeText("RACEMSG", RaceMsgKeys, RaceMsgTranslations, 1) {
}

Message::~Message() {
}

}

GT2KMSGRACEMSG::Message RaceMsgCatalog;
