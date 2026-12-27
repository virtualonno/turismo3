#include "core/menu/message_catalog.h"

const char *GtModeKeys[1] = { "ALREADY_YOU_BOUGHT" };
const char *g_partPurchasedLabel = "\xb9\xd8\xc6\xfe\xba\xd1";

namespace GT2KMSGGTMODE {

Message::Message() : GT2KRealTimeText("GTMODE", GtModeKeys, &g_partPurchasedLabel, 1) {
}

Message::~Message() {
}

}

GT2KMSGGTMODE::Message GtModeCatalog;
