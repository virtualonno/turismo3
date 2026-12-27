#include "core/menu/message_catalog.h"
#include "gt3/edition.h"

#if GT3_LOCALIZED_TEXT
const char *RaceMenuTextKeys[5] = { "Lap", "Laps", "Pt", "Pts", "Running" };
const char *RaceMenuTextTranslations[5] = { "lap", "laps", "pt", "pts", "Running..." };

namespace GT2KMSGRACEMENUTEXT {

Message::Message() : GT2KRealTimeText("RACEMENUTEXT", RaceMenuTextKeys, RaceMenuTextTranslations, 5) {
}

Message::~Message() {
}

}

GT2KMSGRACEMENUTEXT::Message RaceMenuTextCatalog;
#endif
