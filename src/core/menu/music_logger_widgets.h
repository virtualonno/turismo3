#ifndef GT3_MUSIC_LOGGER_WIDGETS_H
#define GT3_MUSIC_LOGGER_WIDGETS_H

#if defined(__GNUG__) && defined(GT3_PLAY_MUSIC_WIDGET_INTERFACE)
#pragma interface
#endif

#include "core/menu/raw_factory.h"
#include "core/menu/music_track.h"

namespace gt2k_menu {

#define DECLARE_FACTORY(Cls) \
public: \
    explicit Cls(const RawWindowParam *param); \
    virtual ~Cls(); \
    static const char *s_className; \
    virtual const char *getClassName() const; \
    static Cls *create(int, int, int, int, int, int, int, int); \
    static Cls *create(const RawWindowParam *param); \
    static bool checkParam(const RawWindowParam *param);

class PlayMusicBox : public RawList {
public:
    char m_label[128];
    MusicTrackId m_track;
    float m_blink;
    struct MusicBoxOwner *m_owner;
    RawCheckBox *m_playCheck;
    RawWindow *m_labelWindow;

    DECLARE_FACTORY(PlayMusicBox)
    virtual void onRawSlot10();
    virtual int onNotify(RawWindow *sender, int message, int arg);
    virtual void onRawStateChange(int focus) __asm__("onRawStateChange__Q29gt2k_menu12PlayMusicBox");
    void setLabel(const char *text);
    void setTrack(const MusicTrackId *track);
    void refreshChild(int checked);
    void setPlaying(int playing);
    void updatePlayback(int enabled);
};

class PlayMusicBoxPop : public PlayMusicBox {
public:
    explicit PlayMusicBoxPop(const RawWindowParam *param);
    static const char *s_className;
    virtual const char *getClassName() const;
    virtual ~PlayMusicBoxPop();
#ifdef GT3_RAW_LIST_VTABLE_IMPL
    void destroy(int flags) __asm__("destroyPlayMusicBoxPop");
#endif
    static PlayMusicBoxPop *create(int, int, int, int, int, int, int, int);
    static PlayMusicBoxPop *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
    virtual void onRawSlot10();
    virtual void onRawStateChange(int focus) __asm__("setTuningOwnerFlag__FUiUi");
};

class PlayModeBox : public RawList {
    float blink;
public:
    explicit PlayModeBox(const RawWindowParam *param);
    static const char *s_className;
    virtual const char *getClassName() const;
    virtual ~PlayModeBox();
#ifdef GT3_RAW_LIST_VTABLE_IMPL
    void destroy(int flags) __asm__("destroyPlayModeBox");
#endif
    static PlayModeBox *create(int, int, int, int, int, int, int, int);
    static PlayModeBox *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
    virtual void onRawSlot10();
    virtual void onRawStateChange(int focus) __asm__("updatePlayModeFocus");
    virtual int selectItemAndNotify(RawListItem *item) __asm__("syncSelection__Q29gt2k_menu13MusicListViewUi");
};

class PlayList : public RawList {
public:
    int m_listReserved;
    RawWindow *m_popup;
    RawList *m_mode;
    void *m_player;
    int m_trackCount;

    explicit PlayList(const RawWindowParam *param);
    static const char *s_className;
    virtual const char *getClassName() const;
    virtual ~PlayList();
#ifdef GT3_RAW_LIST_VTABLE_IMPL
    void destroy(int flags) __asm__("destroyPlayList");
#endif
    static PlayList *create(int, int, int, int, int, int, int, int);
    static PlayList *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
    virtual void onRawSlot10() __asm__("updateCursor__Q29gt2k_menu13MusicListViewUlUl");
    virtual int onNotify(RawWindow *sender, int message, int arg)
        __asm__("onNotify__Q29gt2k_menu14TrackSelectionPQ29gt2k_menu9RawWindowii");
#ifdef GT3_RAW_LIST_VTABLE_IMPL
    virtual void onMoveSlot31() __asm__("transferTrackSelection");
#endif
};

class PlayListBox : public RawWindow {
public:
    struct TrackListView *list;
    explicit PlayListBox(const RawWindowParam *param);
    static const char *s_className;
    virtual const char *getClassName() const;
    virtual ~PlayListBox();
#ifdef GT3_RAW_LIST_VTABLE_IMPL
    void destroy(int flags) __asm__("destroyPlayListBox");
#endif
    static PlayListBox *create(int, int, int, int, int, int, int, int);
    static PlayListBox *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
    virtual void onRawSlot15(int active) __asm__("setPlayListBoxActive");
};

class LoggerProgressBar : public RawWindow {
    int position, total;
    float fullWidth;
    int progress;
    DECLARE_FACTORY(LoggerProgressBar)
    void onProgressUpdate();
    void setPosition(int value) { position = value; }
    void setTotal(int value) { total = value; }
};

class LoggerTrackInfo : public RawListItemFixed {
    DECLARE_FACTORY(LoggerTrackInfo)
};

class LoggerTop : public RawWindow {
    RawWindow *trackSelect, *tracks[2], *progressBar;
    int pending;
    DECLARE_FACTORY(LoggerTop)
    RawWindow *trackSelectWindow() const { return trackSelect; }
    int onNotify(RawWindow *sender, int message, int arg);
    void updateModeColors();
};

struct GraphSectorList;
class LoggerRaceGraph;

class LoggerSector : public RawList {
    RawWindow *buttons, *graph;
    int times[2];
    DECLARE_FACTORY(LoggerSector)
    int time(int channel) const { return times[channel]; }
    RawWindow *graphWindow() const { return graph; }
    void setGraph(RawWindow *window) { graph = window; }
    void setButtons(RawWindow *window) { buttons = window; }
};

class LoggerMapCourse : public RawWindow {
    GraphSectorList *m_sectors;
    DECLARE_FACTORY(LoggerMapCourse)
    void setSectors(GraphSectorList *sectors) { m_sectors = sectors; }
};

class LoggerRaceReplay : public RawWindow {
    struct ReplaySession *session;
    struct GraphRace *race;
    DECLARE_FACTORY(LoggerRaceReplay)
};

class LoggerReplayControl : public RawList {
    GraphSectorList *m_sectors;
    DECLARE_FACTORY(LoggerReplayControl)
    void setSectors(GraphSectorList *sectors) { m_sectors = sectors; }
};

class LoggerReplayRoot : public RawWindow {
    GraphSectorList *m_sectors;
    RawWindow *m_speed[2], *m_total[2], *m_sector[2], *m_average[2];
    LoggerRaceGraph *m_graph;
    DECLARE_FACTORY(LoggerReplayRoot)
    void setGraph(LoggerRaceGraph *graph) { m_graph = graph; }
};

class LoggerGraphMap : public RawWindow {
    DECLARE_FACTORY(LoggerGraphMap)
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
    GraphSectorList *m_sectors;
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

    DECLARE_FACTORY(LoggerRaceGraph)
    virtual void onRawSlot10();
    int inputLocked() const { return m_inputLocked; }
    void setInputLocked(int locked) { m_inputLocked = locked; }
    int graphState() const { return m_graphState; }
    void setGraphState(int state) { m_graphState = state; }
    float height() const { return m_graphHeight; }
    void setHeight(float height) { m_graphHeight = height; }
    int speedRange() const { return m_speedRange; }
    void setSpeedRange(int range) { m_speedRange = range; }
    float scrollOffset() const { return m_scrollOffset; }
    void setScrollOffset(float offset) { m_scrollOffset = offset; }
    float selectedDistance() const { return m_selectedDistance; }
    float courseLength() const { return m_courseLength; }
    float scale() const { return m_scale; }
    void setScale(float scale) { m_scale = scale; }
    float cursorWidth() const { return 3.0f / m_scale; }
    float paddedEnd() const { return m_viewEnd + m_scale * 5.0f; }
    float paddedStart() const { return m_viewStart - m_scale * 5.0f; }
    void selectSector(int index);
    float sectorStart(int index) const;
    float sectorEnd(int index) const;
    float sectorStartInline(int index) const { return m_sectorDistances[index]; }
    float sectorEndInline(int index) const;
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
    struct ReplaySectorList *m_sectors;
    LoggerRaceGraph *m_graph;
    struct ReplaySession *session;
    struct GraphRace *race;
    void *log, *channels[2];
    RawWindow *m_speed[2], *m_total[2], *m_sector[2], *m_average[2];
    RawWindow *m_point;
    int active;
    DECLARE_FACTORY(LoggerGraphRoot)
    void setGraph(LoggerRaceGraph *graph) { m_graph = graph; }
    void *channel(int index) const { return channels[index]; }
    void *logData() const { return log; }
    struct GraphRace *graphRace() const { return race; }
    struct ReplaySession *replaySession() const { return session; }
    virtual int onKeyEvent(RawEvent *event);
    virtual int onNotify(RawWindow *sender, int message, int arg);
    void refresh();
};

class LoggerRoot : public RawWindow {
    int selection, owner;
    LoggerSector *m_sectors;
    LoggerReplayRoot *m_replay;
    LoggerGraphRoot *m_graph;
    DECLARE_FACTORY(LoggerRoot)
    LoggerGraphRoot *graph() const { return m_graph; }
    LoggerReplayRoot *replay() const { return m_replay; }
    LoggerSector *sectors() const { return m_sectors; }
    int selected() const { return selection; }
    virtual int onKeyEvent(RawEvent *event);
};

class LoggerReplay : public RawWindow {
    struct LoggerGraphControls *root;
    DECLARE_FACTORY(LoggerReplay)
};

#undef DECLARE_FACTORY

} // namespace gt2k_menu

#endif
