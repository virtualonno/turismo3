#ifndef GT3_RACE_RESULT_H
#define GT3_RACE_RESULT_H

#include "gt3/edition.h"
#include "race_result_base.h"

class ResultImplementRecords : public RaceResultBase {
public:
    virtual void initialize(ResultContext *context, int replay);
    virtual void reset();
    virtual void update(ResultContext *context, Control *control)
        __asm__("updateRecords__17ResultRecordsViewP13ResultContextP7Control");
    virtual void draw(Surface *surface, void *extra)
        __asm__("draw__14RecordsReadoutP12SpeedContextPv");
    virtual void finishResult(ResultContext *context)
        __asm__("finishAndRank__17ResultRecordsViewP13ResultContext");
    virtual int computeRank(ResultContext *context);
    virtual void drawRecord(ResultContext *context)
        __asm__("drawRecordTime__FP13RecordReadoutP12SpeedContext");
    virtual unsigned int recordTime(const ResultContext *context) const;
#if GT3_LOCALIZED_TEXT
    virtual const char *recordHeading() const
        __asm__("recordHeading__C17ResultRecordsView");
#endif

protected:
    int recordsEnabled;
    float initialDelay;
    float displayDuration;
    int rank;
    int displayState;
};

// The result panel as the race results hold it, by the parts they reach into.
struct ResultWindow {
    unsigned char rows[2256];
    ResultIcon *icons;
    unsigned char state[0x920 - 12 - 2260];
    ~ResultWindow() __asm__("_$_12ResultWindow");
    void open(int rowCount, int mode, float delay);
    void clearRows() __asm__("clearRows__11ResultPanel");
    void show() __asm__("show__11ResultPanel");
    void update() __asm__("update__11ResultPanel");
    void hide() __asm__("hide__11ResultPanel");
    void draw(Surface *surface) __asm__("draw__11ResultPanelP7Surface");
    int finished() const __asm__("finished__C11ResultPanel");
    void exitAfter(float seconds) __asm__("exitAfter__11ResultPanelf");
    void setIcon(int row, int icon) __asm__("setIcon__11ResultPanelii");
    void setName(int row, const char *model, const char *label) __asm__("setName__11ResultPaneliPCcT2");
    void setPoints(int row, int points) __asm__("setPoints__11ResultPanelii");
    void setLaps(int row, int laps) __asm__("setLaps__11ResultPanelii");
    void setTime(int row, int time, int laps) __asm__("setTime__11ResultPaneliii");
    void select(int row) __asm__("select__11ResultPaneli");
};

class ResultArcade : public RaceResultBase {
protected:
    ResultWindow window;
    int active;
    enum FinishState { Racing, Finished };
    FinishState rowFlags[7];
    int waiting;
    float remaining;
    int timed;

public:
    virtual void initialize(ResultContext *context, int replay);
    virtual void reset() __asm__("resetPanel__16ResultArcadeView");
    virtual void update(ResultContext *context, Control *control)
        __asm__("advance__12ResultArcadeP13ResultContext");
    virtual void draw(Surface *surface, void *extra)
        __asm__("drawPanel__16ResultArcadeViewP7Surface");
    virtual void carFinished(ResultContext *context, int index)
        __asm__("buildRanking__12ResultArcadeP13ResultContext");
    virtual void finishResult(ResultContext *context)
        __asm__("showPanel__16ResultArcadeView");
    virtual void advancePanel(ResultContext *context, int skip)
        __asm__("advanceArcade__16ResultArcadeViewP13ResultContexti");
    virtual void updateRow(int row, Standing *entry)
        __asm__("updateRaceResultRow");
    void fillFinishers(ResultContext *context)
        __asm__("fillFinishers__17ArcadeFinishOrderP13ResultContext");
};

struct ResultRank {
    ResultRank *next;
    int points;
    Standing *entry;
};

class ResultChampionship : public ResultArcade {
protected:
    ResultRank ranks[7];
    ResultRank *firstRank;
    int round;

public:
    virtual void initialize(ResultContext *context, int replay);
    virtual void update(ResultContext *context, Control *control)
        __asm__("advance__18ChampionshipResultP13ResultContextP7Control");
    int expired();
    void rankByPoints(ResultContext *context);
};

class ResultMachineTest : public ResultImplementRecords {
protected:
    int useMaxSpeed;
    int test;

public:
#if GT3_LOCALIZED_TEXT
    virtual int computeRank(ResultContext *context)
        __asm__("computeMachineTestRank__17ResultRecordsViewP13ResultContext");
#else
    virtual int computeRank(ResultContext *context)
        __asm__("computeRank__19MachineTestRankViewP13ResultContext");
#endif
    virtual void drawRecord(ResultContext *context)
        __asm__("drawMachineRecord__FP14MachineReadoutP12SpeedContext");
#if GT3_LOCALIZED_TEXT
    virtual const char *recordHeading() const
        __asm__("courseHeading__C17ResultRecordsView");
#endif
    void setTest(int type);
#if GT3_REVISED_HUD_EVENTS
    void shortenDelay();
#endif
};

class ResultTimeTrial : public ResultImplementRecords {
    int trialIndex;

public:
    virtual int computeRank(ResultContext *context)
        __asm__("computeTimeTrialRank__17ResultRecordsViewP13ResultContext");
    void setTrialIndex(int index);
};

class ResultFreeRun : public ResultImplementRecords {
    char courseName[32];

public:
    virtual void initialize(ResultContext *context, int replay);
    virtual int computeRank(ResultContext *context)
        __asm__("computeFreeRunRank__17ResultRecordsViewP13ResultContext");
    virtual unsigned int recordTime(const ResultContext *context) const
        __asm__("bestLapTime__C13ResultFreeRunPC13ResultContext");
    void setCourseName(const char *name);
};

class ResultLinkBattle : public ResultArcade {
    float timeout;
    int counting;

public:
    virtual ~ResultLinkBattle();
    virtual void initialize(ResultContext *context, int replay);
    virtual void update(ResultContext *context, Control *control)
        __asm__("advance__16ResultLinkBattleP13ResultContext");
    virtual void carFinished(ResultContext *context, int index)
        __asm__("buildRanking__16ResultLinkBattleP13ResultContext");
    virtual void advancePanel(ResultContext *context, int skip)
        __asm__("advanceLink__16ResultArcadeViewP13ResultContext");
};

class Result2PBattle : public ResultArcade {
public:
    virtual ~Result2PBattle();
    virtual void initialize(ResultContext *context, int replay);
    virtual int ownsCar(int car) const __asm__("expired__14Result2PBattle");
    virtual void advancePanel(ResultContext *context, int skip)
        __asm__("advanceTwoPlayer__16ResultArcadeViewP13ResultContext");
};

#endif
