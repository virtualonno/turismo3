#ifndef GT3_RACE_RESULT_BASE_H
#define GT3_RACE_RESULT_BASE_H

#ifdef __GNUG__
#pragma interface
#endif

struct Standing {
    unsigned char reserved[16];
    Standing *next;
    int carIndex;
};

struct RaceCompetitor;

struct RaceStandings {
    unsigned char reserved[8];
    RaceCompetitor **cars;
    unsigned char reservedAfterCars[8];
    Standing *first;
};

struct Surface;
struct Control;
struct ResultIcon;

struct ResultContext {
    unsigned char reserved[24];
    RaceStandings *standings;
};

class RaceResultBase {
protected:
    int complete;
    int carIndex;

public:
    RaceResultBase() : complete(0), carIndex(0) {}
    virtual ~RaceResultBase() {}
    virtual void initialize(ResultContext *context, int replay);
    virtual void reset();
    virtual void update(ResultContext *context, Control *control)
        __asm__("watchFinishes__15RaceResultStepsP13ResultContextP7Control");
    virtual void draw(Surface *surface, void *extra)
        __asm__("draw__14RaceResultBaseP7Surface");
    virtual void carFinished(ResultContext *context, int car);
    virtual void finishResult(ResultContext *context)
        __asm__("finish__14RaceResultBase");
    virtual int ownsCar(int car) const;

    int isComplete() const;
    int car() const;
    void setCar(int index);
    int findPosition(const ResultContext *context) const;
};

#endif
