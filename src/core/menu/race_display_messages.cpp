#include "core/menu/message_catalog.h"
#include "gt3/edition.h"

#define RACE_NOTICES(ENTRY) \
    ENTRY("TimeLimit", "Time Limit") \
    ENTRY("GameOver", "GAME OVER") \
    ENTRY("WrongWay", "WRONG WAY") \
    ENTRY("PleaseConnect", "\xc0\xdc\xc2\xb3\xa5\xa8\xa5\xe9\xa1\xbc") \
    ENTRY("WaitOther", "\xc1\xea\xbc\xea\xa4\xce\xb1\xfe\xc5\xfa\xa4\xf2\xc2\xd4\xa4\xc3\xa4\xc6\xa4\xa4\xa4\xde\xa4\xb9") \
    ENTRY("AutoDrive", "AUTO DRIVE") \
    ENTRY("ExamFail", "\xbc\xba\xb3\xca\xa4\xc7\xa4\xb9") \
    ENTRY("ExamTimeOver", "\xa5\xbf\xa5\xa4\xa5\xe0\xa5\xaa\xa1\xbc\xa5\xd0\xa1\xbc") \
    ENTRY("TimeTrialFail", "\xbc\xba\xb3\xca\xa4\xc7\xa4\xb9") \
    ENTRY("PitIn", "%s \xa4\xac\xa5\xd4\xa5\xc3\xa5\xc8\xa5\xa4\xa5\xf3\xa4\xb7\xa4\xde\xa4\xb7\xa4\xbf") \
    ENTRY("PolePosition", "%s \xa4\xac\xbb\xc3\xc4\xea\xa5\xdd\xa1\xbc\xa5\xeb\xa5\xdd\xa5\xb8\xa5\xb7\xa5\xe7\xa5\xf3\xa4\xc7\xa4\xb9") \
    ENTRY("StartQualify", "\xcd\xbd\xc1\xaa\xa5\xa2\xa5\xbf\xa5\xc3\xa5\xaf\xa4\xf2\xb3\xab\xbb\xcf\xa4\xb7\xa4\xc6\xb2\xbc\xa4\xb5\xa4\xa4") \
    ENTRY("ReadyQualify", "\xa3\xb1\xbc\xfe\xa4\xce\xa5\xa6\xa5\xa9\xa1\xbc\xa5\xe0\xa5\xa2\xa5\xc3\xa5\xd7\xb8\xe5\xa4\xcb\xa5\xa2\xa5\xbf\xa5\xc3\xa5\xaf\xb3\xab\xbb\xcf\xa4\xc7\xa4\xb9") \
    ENTRY("RecordEnd", "\xa5\xea\xa5\xd7\xa5\xec\xa5\xa4\xa4\xce\xb5\xad\xcf\xbf\xa4\xf2\xbd\xaa\xce\xbb\xa4\xb7\xa4\xde\xa4\xb7\xa4\xbf") \
    ENTRY("EnduranceFinal", "\xa5\xd5\xa5\xa1\xa5\xa4\xa5\xca\xa5\xeb\xa5\xe9\xa5\xc3\xa5\xd7\xa4\xc7\xa4\xb9") \
    ENTRY("EnduranceLaps", "\xa4\xa2\xa4\xc8 %d \xa5\xe9\xa5\xc3\xa5\xd7\xa4\xc7\xa4\xb9") \
    ENTRY("FreeRunReady", "\xbc\xa1\xa4\xce\xa5\xb3\xa5\xf3\xa5\xc8\xa5\xed\xa1\xbc\xa5\xeb\xa5\xe9\xa5\xa4\xa5\xf3\xa4\xab\xa4\xe9\xb7\xd7\xc2\xac\xb3\xab\xbb\xcf\xa4\xb7\xa4\xde\xa4\xb9") \
    ENTRY("FreeRunHelp", "\xa5\xbb\xa5\xc3\xa5\xb7\xa5\xe7\xa5\xf3\xbd\xaa\xce\xbb\xa4\xcf START \xa5\xdc\xa5\xbf\xa5\xf3\xa4\xc7\xa4\xb9")

#define RACE_LABELS(ENTRY) \
    ENTRY("PlayerWin", "PLAYER %d WIN!") \
    ENTRY("QualifyMode", "QUALIFY") \
    ENTRY("DemoMode", "DEMONSTRATION") \
    ENTRY("LiveMode", "LIVE") \
    ENTRY("ReplayMode", "REPLAY") \
    ENTRY("LapDiffInfo", "%d Laps") \
    ENTRY("PPTimeLabel", "P.P.") \
    ENTRY("TotalTimeLabel", "Total") \
    ENTRY("BestTimeLabel", "Best") \
    ENTRY("LastTimeLabel", "Last") \
    ENTRY("LapTimeLabel", "Lap") \
    ENTRY("RecordTimeLabel", "Record") \
    ENTRY("RecordLapLabel", "Record Lap") \
    ENTRY("TimeLabel", "Time") \
    ENTRY("RecordSpeedLabel", "Record") \
    ENTRY("SessionSpeedLabel", "Best") \
    ENTRY("FastestTimeLabel", "Fastest") \
    ENTRY("TrialTimeLabel", "Time") \
    ENTRY("LapCountLabel", "Lap") \
    ENTRY("Rank1st", "1st") \
    ENTRY("Rank2nd", "2nd") \
    ENTRY("Rank3rd", "3rd") \
    ENTRY("Rank4th", "4th") \
    ENTRY("Rank5th", "5th") \
    ENTRY("Rank6th", "6th") \
    ENTRY("Rank7th", "7th") \
    ENTRY("Rank8th", "8th") \
    ENTRY("Rank9th", "9th") \
    ENTRY("Rank10th", "10th") \
    ENTRY("Rank11th", "11th") \
    ENTRY("Rank12th", "12th") \
    ENTRY("MaxSpeed", "Max Speed") \
    ENTRY("NewRecord", "NEW RECORD") \
    ENTRY("RecordTime", "RECORD TIME") \
    ENTRY("RecordSpeed", "RECORD SPEED") \
    ENTRY("PrizeGold", "GOLD") \
    ENTRY("PrizeSilver", "SILVER") \
    ENTRY("PrizeBronze", "BRONZE")

#if !GT3_LOCALIZED_TEXT
#define DISPLAY_MESSAGES(ENTRY) RACE_NOTICES(ENTRY)
#else
#define DISPLAY_MESSAGES(ENTRY) RACE_NOTICES(ENTRY) RACE_LABELS(ENTRY)
#endif

#define DISPLAY_KEY(key, text) key,
#define DISPLAY_TEXT(key, text) text,
const char *RaceDisplayKeys[] = { DISPLAY_MESSAGES(DISPLAY_KEY) };
enum { DisplayMessageCount = sizeof(RaceDisplayKeys) / sizeof(RaceDisplayKeys[0]) };
const char *RaceDisplayTranslations[DisplayMessageCount] = { DISPLAY_MESSAGES(DISPLAY_TEXT) };
#undef DISPLAY_KEY
#undef DISPLAY_TEXT
#undef DISPLAY_MESSAGES
#undef RACE_LABELS
#undef RACE_NOTICES

namespace GT2KMSGRACEDISPLAY {

Message::Message() : GT2KRealTimeText("RACEDISPLAY", RaceDisplayKeys, RaceDisplayTranslations, DisplayMessageCount) {
}

Message::~Message() {
}

}

GT2KMSGRACEDISPLAY::Message RaceDisplayCatalog;
