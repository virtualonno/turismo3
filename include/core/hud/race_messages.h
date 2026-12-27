#ifndef CORE_HUD_RACE_MESSAGES_H
#define CORE_HUD_RACE_MESSAGES_H

// Slots in the RACEDISPLAY catalog, updated in place when the language changes.
extern const char *RaceDisplayTranslations[];

// The slots by catalog key. The Japanese release has only those up to FreeRunHelp and
// writes the labels after them in its code.
namespace RaceMessage {
    enum {
        TimeLimit, GameOver, WrongWay, PleaseConnect, WaitOther, AutoDrive,
        ExamFail, ExamTimeOver, TimeTrialFail,
        PitIn, PolePosition, StartQualify, ReadyQualify, RecordEnd,
        EnduranceFinal, EnduranceLaps, FreeRunReady, FreeRunHelp,

        PlayerWin, QualifyMode, DemoMode, LiveMode, ReplayMode,
        LapDiffInfo, PPTimeLabel, TotalTimeLabel, BestTimeLabel, LastTimeLabel,
        LapTimeLabel, RecordTimeLabel, RecordLapLabel, TimeLabel, RecordSpeedLabel,
        SessionSpeedLabel, FastestTimeLabel, TrialTimeLabel, LapCountLabel,
        Rank1st, Rank2nd, Rank3rd, Rank4th, Rank5th, Rank6th,
        Rank7th, Rank8th, Rank9th, Rank10th, Rank11th, Rank12th,
        MaxSpeed, NewRecord, RecordTime, RecordSpeed,
        PrizeGold, PrizeSilver, PrizeBronze
    };
}

#endif
