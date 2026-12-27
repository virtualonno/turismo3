#include "core/menu/message_catalog.h"

const char *ShortMenuKeys[6] = {
    "SESSION_BRFORE", "SESSION_AFTER", "LAPS_SINGLE", "LAPS_PLURAL", "POINT_SINGLE", "POINT_PLURAL"
};
const char *ShortMenuTranslations[6] = { "\xc2\xe8", "\xc0\xef", "Lap", "Laps", "pt", "pts" };

namespace GT2KMSGSHORTMENU {

Message::Message() : GT2KRealTimeText("SHORTMENU", ShortMenuKeys, ShortMenuTranslations, 6) {
}

Message::~Message() {
}

}

GT2KMSGSHORTMENU::Message ShortMenuCatalog;
