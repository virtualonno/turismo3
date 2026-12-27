#ifndef GT3_CORE_MENU_LOGGER_GRAPH_H
#define GT3_CORE_MENU_LOGGER_GRAPH_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/menu/raw_factory.h"

namespace gt2k_menu {

#define DECLARE_LOGGER_WINDOW(Cls) \
public: \
    explicit Cls(const RawWindowParam *param); \
    virtual ~Cls(); \
    static const char *s_className; \
    virtual const char *getClassName() const; \
    static Cls *create(int, int, int, int, int, int, int, int); \
    static Cls *create(const RawWindowParam *param); \
    static bool checkParam(const RawWindowParam *param);

class LoggerRaceGraph;

class LoggerSector : public RawList {
    RawWindow *buttons;
    LoggerRaceGraph *graph;
    int times[2];
    DECLARE_LOGGER_WINDOW(LoggerSector)
    void setButtons(RawWindow *window) { buttons = window; }
    void setGraph(LoggerRaceGraph *window) { graph = window; }
    int time(int channel) const { return times[channel]; }
    virtual int selectItem(RawListItem *item);
    virtual int onKeyEvent(RawEvent *event);
    virtual int onNotify(RawWindow *sender, int message, int arg);
};

class LoggerMapCourse : public RawWindow {
    LoggerSector *m_sectors;
    DECLARE_LOGGER_WINDOW(LoggerMapCourse)
    virtual void onRawSlot13();
    void setSectors(LoggerSector *sectors) { m_sectors = sectors; }
};

class LoggerRaceReplay : public RawWindow {
    struct ReplaySession *session;
    struct GraphRace *race;
    DECLARE_LOGGER_WINDOW(LoggerRaceReplay)
};

class LoggerReplayControl : public RawList {
    LoggerSector *m_sectors;
    DECLARE_LOGGER_WINDOW(LoggerReplayControl)
    virtual int onNotify(RawWindow *sender, int message, int arg);
    void setSectors(LoggerSector *sectors) { m_sectors = sectors; }
};

class LoggerReplayRoot : public RawWindow {
    LoggerSector *m_sectors;
    RawWindow *m_speed[2], *m_total[2], *m_sector[2], *m_average[2];
    LoggerRaceGraph *m_graph;
    DECLARE_LOGGER_WINDOW(LoggerReplayRoot)
    virtual void onRawSlot10();
    virtual int onKeyEvent(RawEvent *event);
    virtual int onNotify(RawWindow *sender, int message, int arg);
    void setGraph(LoggerRaceGraph *graph) { m_graph = graph; }
};

class LoggerGraphMap : public RawWindow {
    DECLARE_LOGGER_WINDOW(LoggerGraphMap)
};

struct LoggerSample {
    struct Motion {
        unsigned short gear : 3;
        unsigned short speed : 13;
    };
    union {
        unsigned short speedAndGear;
        Motion motion;
    };
    unsigned char throttle;
    unsigned char brake;
    short x, z;
};

struct GraphColor { float red, green, blue, alpha; };
extern GraphColor channelColors[2];
struct LoggerData {
    enum { capacity = 16384 };
    LoggerSample samples[2][capacity];
    int counts[2];
    float sampleStep;
    float getSpeedAt(int channel, float distance);
    float getSample4At(float distance, int channel);
    float getSample6At(float distance, int channel);
    float getMinSpeed(float start, float end, int channel);
    float getMaxSpeed(float start, float end, int channel);
    float getAvgSpeed(float start, float end, int channel);
    float getAvgThrottle(float start, float end, int channel);
};
struct SampleSeries;

enum SectorState { SectorHidden, SectorVisible };

class LoggerRaceGraph : public RawWindow {
    friend class LoggerGraphRoot;
protected:
    LoggerSector *m_sectors;
    SampleSeries *m_tracks[2];
    unsigned char m_graphData[816 - 496];
    float m_sectorDistances[122];
    int m_sectorCount;
    float m_courseLength;
    float m_scale;
    float m_selectedDistance;
    float m_scrollOffset;
    SectorState m_sectorVisible[40];
    float m_viewStart;
    float m_viewEnd;
    int m_speedRange;
    float m_graphHeight;
    int m_graphState;
    int m_inputLocked;

    DECLARE_LOGGER_WINDOW(LoggerRaceGraph)
    virtual void onRawSlot13();
    float scale() const { return m_scale; }
    void setScale(float scale) { m_scale = scale; }
    float courseLength() const { return m_courseLength; }
    float selectedDistance() const { return m_selectedDistance; }
    float scrollOffset() const { return m_scrollOffset; }
    void setScrollOffset(float offset) { m_scrollOffset = offset; }
    void setSpeedRange(int range) { m_speedRange = range; }
    int speedRange() const { return m_speedRange; }
    void setHeight(float height) { m_graphHeight = height; }
    float height() const { return m_graphHeight; }
    int graphState() const { return m_graphState; }
    void setGraphState(int state) { m_graphState = state; }
    int inputLocked() const { return m_inputLocked; }
    void setInputLocked(int locked) { m_inputLocked = locked; }
    void selectSector(int index);
    float sectorStart(int index) const;
    float sectorEnd(int index) const;
    float paddedStart() const;
    float paddedEnd() const;
    float cursorWidth() const;
    float sectorLength(int index) const;
    void selectDistance(float distance);
    float graphHeight() const;
    void drawChannel(int index, float top);
    void drawPedals(int index, float top);
    void drawSpeed(int index, float top);
    void plotSpeed(int index, float top, float range, float (*level)(const LoggerSample *), GraphColor *color);
    void fillPedal(int index, float (*level)(const LoggerSample *), GraphColor *color, float top, float range);
    void drawGrid(float top, float range, int maxSpeed);
    void drawDistanceScale(float top);
    void drawSpeedScale(float top);
    void drawPedalScale(float top, int upper, int lower);
    void drawCursor(float top, int primary, int secondary);
    static float throttleLevel(const LoggerSample *sample);
    static float brakeLevel(const LoggerSample *sample);
    static float gearLevel(const LoggerSample *sample);
    static float speedKmh(const LoggerSample *sample);
};

class LoggerGraphRoot : public RawWindow {
    RawWindow *operation;
    struct GraphOperation *controls;
    LoggerSector *m_sectors;
    LoggerRaceGraph *m_graph;
    struct ReplaySession *session;
    struct GraphRace *race;
    void *log, *channels[2];
    RawWindow *m_speed[2], *m_total[2], *m_sector[2], *m_average[2];
    RawWindow *m_point;
    int active;
    DECLARE_LOGGER_WINDOW(LoggerGraphRoot)
    struct ReplaySession *replaySession() const { return session; }
    struct GraphRace *graphRace() const { return race; }
    void *logData() const { return log; }
    void *channel(int index) const { return channels[index]; }
    void setGraph(LoggerRaceGraph *graph) { m_graph = graph; }
    virtual int onKeyEvent(RawEvent *event);
    virtual int onNotify(RawWindow *sender, int message, int arg);
    virtual void onRawSlot10();
};

class LoggerRoot : public RawWindow {
    int selection, owner;
    LoggerSector *m_sectors;
    LoggerReplayRoot *m_replay;
    LoggerGraphRoot *m_graph;
    DECLARE_LOGGER_WINDOW(LoggerRoot)
    virtual int onNotify(RawWindow *sender, int message, int arg);
    int selected() const { return selection; }
    LoggerSector *sectors() const { return m_sectors; }
    LoggerReplayRoot *replay() const { return m_replay; }
    LoggerGraphRoot *graph() const { return m_graph; }
    virtual int onKeyEvent(RawEvent *event);
};

class LoggerReplay : public RawWindow {
    struct LoggerGraphControls *root;
    DECLARE_LOGGER_WINDOW(LoggerReplay)
    virtual int onNotify(RawWindow *sender, int message, int arg);
};

#undef DECLARE_LOGGER_WINDOW

} // namespace gt2k_menu

#endif
