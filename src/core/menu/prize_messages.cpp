#include "core/menu/message_catalog.h"

const char *PrizeKeys[2] = { "BONUS_PREFIX", 0 };
const char *PrizeTranslations[2] = { "\xbe\xde\xb6\xe2", 0 };

namespace GT2KMSGPRIZE_RT_MSG {

Message::Message() : GT2KRealTimeText("PRIZE_RT_MSG", PrizeKeys, PrizeTranslations, 1) {
}

Message::~Message() {
}

}

GT2KMSGPRIZE_RT_MSG::Message PrizeCatalog;
