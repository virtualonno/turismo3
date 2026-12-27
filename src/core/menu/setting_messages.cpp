#include "core/menu/message_catalog.h"
#include "gt3/edition.h"

#if GT3_MULTI_LANGUAGE_BOOT
#define SETTING_LAPS(keyOrText) keyOrText,
#else
#define SETTING_LAPS(keyOrText)
#endif

const char *SettingKeys[] = {
    "UNIT_KGF_MM", "UNIT_MM", "UNIT_LEVEL", "UNIT_DEGREE", "CUSTOM", SETTING_LAPS("UNIT_LAPS")
};
enum { SettingMessageCount = sizeof(SettingKeys) / sizeof(SettingKeys[0]) };
const char *SettingTranslations[SettingMessageCount] = {
    "kgf/mm", "mm", "Level", "\xa1\xeb", "CUSTOM", SETTING_LAPS("%d lap(s)")
};
#undef SETTING_LAPS

namespace GT2KMSGSETTING {

Message::Message() : GT2KRealTimeText("SETTING", SettingKeys, SettingTranslations, SettingMessageCount) {
}

Message::~Message() {
}

}

GT2KMSGSETTING::Message SettingCatalog;
