#ifndef GT3_RACE_MODES_H
#define GT3_RACE_MODES_H

#include "gt3/edition_manifest.h"

struct SolitaireGhost;

// Race-mode registration uses these names independently of GNU RTTI.
// Allocation sizes include the as-yet unmodeled mode state.
#define RACE_MODE_SIZE(us, jp, eu) GT3_SELECT_EDITION(us, jp, eu)

#if defined(GT3_EMIT_RACE_SPLIT_BATTLE_RTTI) || defined(GT3_EMIT_RACE_LINK_BATTLE_RTTI)
struct RaceBasicBaseRtti {
    virtual void _rtti_key();
};
#endif

class RaceBasic
#if defined(GT3_EMIT_RACE_SPLIT_BATTLE_RTTI) || defined(GT3_EMIT_RACE_LINK_BATTLE_RTTI)
    : public RaceBasicBaseRtti
#endif
{
protected:
#if defined(GT3_EMIT_RACE_SPLIT_BATTLE_RTTI) || defined(GT3_EMIT_RACE_LINK_BATTLE_RTTI)
    virtual void _rtti_key();
#else
    const unsigned int *dispatch;
#endif
    void *organization;
    void *conductor;
    void *music;
    unsigned char modeData[0xc8c0 - 16];
public:
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceBasic();
    static RaceBasic *create();
    static RaceBasic *construct(void *memory);
    static const char *className();
};

#if !defined(GT3_EMIT_RACE_SPLIT_BATTLE_RTTI) && !defined(GT3_EMIT_RACE_LINK_BATTLE_RTTI)
class RaceBasicWithRaceDisplay : public RaceBasic {};

class RaceSinglePlayer : public RaceBasicWithRaceDisplay {
    unsigned char modeData[RACE_MODE_SIZE(0x16ec0, 0x13ec0, 0x16ec0) - sizeof(RaceBasicWithRaceDisplay)];
public:
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceSinglePlayer();
    static RaceSinglePlayer *create();
    static RaceSinglePlayer *construct(void *memory);
    static const char *className();
};

extern void race_single_player_dtor(void *, int);

struct SingleModeBase : RaceSinglePlayer {
    ~SingleModeBase() { race_single_player_dtor(this, 0); }
};
#endif

extern "C" {
void __29DynamicsConductorFreePractice(void *);
void __9RacePause(void *);
void _$_9RacePause(void *, int);
void __11ReplayPausePv(void *, void *);
void _$_11ReplayPause(void *, int);
}

struct CarIconBuffer {
    unsigned char data[8260];
    CarIconBuffer();
};

struct GridIcons {
    CarIconBuffer icons[7];
    GridIcons(const unsigned int *) {}
};

struct ModePause {
    unsigned char state[0x2ac];
    ModePause() { __9RacePause(this); }
    explicit ModePause(const unsigned int *) { __9RacePause(this); }
    ~ModePause() { _$_9RacePause(this, 0); }
};

struct ModeReplayPause {
    unsigned char state[0x540];
    ModeReplayPause() { __11ReplayPausePv(this, 0); }
    ~ModeReplayPause() { _$_11ReplayPause(this, 0); }
};

struct PracticeDynamics {
    unsigned char state[0x33c40 - 0x25888];
    PracticeDynamics() { __29DynamicsConductorFreePractice(this); }
};

struct VirtualSlot;
extern const int RaceResultBaseDispatch[] __asm__("_vt$14RaceResultBase");
extern const VirtualSlot ArcadeResultDispatch[] __asm__("_vt$12ResultArcade");
extern const VirtualSlot ChampionshipResultDispatch[] __asm__("_vt$18ResultChampionship");
extern "C" void __12ResultWindow(void *);
extern "C" void _$_12ResultWindow(void *, int);
extern "C" void __29DynamicsConductorSinglePlayer(void *);

struct ResultState {
    int state, timer;
    const int *dispatch;
    ResultState() : state(0), timer(0), dispatch(RaceResultBaseDispatch) {}
    ~ResultState() { dispatch = RaceResultBaseDispatch; }
};

struct ModeResultWindow {
    unsigned char data[0x920 - 12];
    ModeResultWindow(const int *) { __12ResultWindow(this); }
    ~ModeResultWindow() { _$_12ResultWindow(this, 2); }
};

struct ArcadeResults : ResultState {
    ModeResultWindow window;
    int rowState[11];
    ArcadeResults() : window(dispatch = reinterpret_cast<const int *>(ArcadeResultDispatch)) {}
};

struct ChampionshipResults : ArcadeResults {
    unsigned char standings[0x54];
    int current, round;
    ChampionshipResults() {
        round = 0;
        current = 0;
        dispatch = reinterpret_cast<const int *>(ChampionshipResultDispatch);
    }
};

struct SingleModeDynamics {
    unsigned char state[0x34580 - 0x261d4];
    SingleModeDynamics() { __29DynamicsConductorSinglePlayer(this); }
};

#if !defined(GT3_EMIT_RACE_SPLIT_BATTLE_RTTI) && !defined(GT3_EMIT_RACE_LINK_BATTLE_RTTI)
class RaceArcade : public SingleModeBase {
    GridIcons grid;
    ArcadeResults results;
    ModePause pause;
    ModeReplayPause replay;
    SingleModeDynamics dynamics;
public:
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceArcade();
    static RaceArcade *create();
    static RaceArcade *construct(void *memory);
    static const char *className();
};

class RaceArcadeSingle : public RaceArcade {
public:
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceArcadeSingle() __asm__("race_arcade_single_ctor__FPv");
    static RaceArcadeSingle *create();
    static const char *className();
};

// RaceArcade has a separate out-of-line teardown; its members are not
// destroyed individually on failure to construct the demo's pause menus.
struct ArcadeDemoBase {
    const unsigned int *dispatch;
    unsigned char state[0xc888 - 4];
    struct Listener {
        virtual ~Listener();
        virtual void begin();
        virtual void update();
        virtual void end();
        virtual void notify(int event);
    } *listener;
    unsigned char arcade[sizeof(RaceArcade) - 0xc88c];
    ArcadeDemoBase() __asm__("__10RaceArcade");
    ~ArcadeDemoBase();
};

class RaceArcadeDemo : public ArcadeDemoBase {
    int timer;
    ModePause pause;
    ModeReplayPause replay;
    unsigned char pad_demo_tail[16];
public:
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceArcadeDemo();
    static RaceArcadeDemo *create();
    static RaceArcadeDemo *construct(void *memory);
    static const char *className();
};

class RaceFreePractice : public SingleModeBase {
    GridIcons grid;
    ModePause pause;
    ModeReplayPause replay;
    PracticeDynamics dynamics;
public:
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceFreePractice();
    static RaceFreePractice *create();
    static RaceFreePractice *construct(void *memory);
    static const char *className();
};
#endif

template <int Players>
class RaceBattleT : public RaceBasic {
public:
#if defined(GT3_EMIT_RACE_SPLIT_BATTLE_RTTI) || defined(GT3_EMIT_RACE_LINK_BATTLE_RTTI)
    virtual ~RaceBattleT() {}
#else
    RaceBattleT();
#endif
};

#ifndef GT3_EMIT_RACE_LINK_BATTLE_RTTI
class RaceSplitBattle : public RaceBattleT<2> {
    unsigned char modeData[RACE_MODE_SIZE(0x3ec80, 0x38c40, 0x3ec80) - sizeof(RaceBattleT<2>)];
public:
#ifdef GT3_EMIT_RACE_SPLIT_BATTLE_RTTI
    virtual ~RaceSplitBattle() {}
#endif
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceSplitBattle();
    static RaceSplitBattle *create();
    static RaceSplitBattle *construct(void *memory);
    static const char *className();
};
#endif

#ifndef GT3_EMIT_RACE_SPLIT_BATTLE_RTTI
class RaceLinkBattle : public RaceBattleT<8> {
    unsigned char modeData[RACE_MODE_SIZE(0x35000, 0x32000, 0x35000) - sizeof(RaceBattleT<8>)];
public:
#ifdef GT3_EMIT_RACE_LINK_BATTLE_RTTI
    virtual ~RaceLinkBattle() {}
#endif
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceLinkBattle();
    static RaceLinkBattle *create();
    static RaceLinkBattle *construct(void *memory);
    static const char *className();
};
#endif

#if !defined(GT3_EMIT_RACE_SPLIT_BATTLE_RTTI) && !defined(GT3_EMIT_RACE_LINK_BATTLE_RTTI)
class RaceSolitaire : public RaceBasic {
    unsigned char modeData[RACE_MODE_SIZE(0x21800, 0x1b800, 0x21c00) - sizeof(RaceBasic)];
public:
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceSolitaire();
    static RaceSolitaire *create();
    static RaceSolitaire *construct(void *memory);
    static const char *className();
};

extern "C" void destroySolitaireMode(void *, int);

struct SoloModeBase : RaceSolitaire {
    ~SoloModeBase() { destroySolitaireMode(this, 0); }
};

struct RetryModePause {
    unsigned char state[0x2d0];
    RetryModePause();
    ~RetryModePause();
};

struct TrialResults : ResultState {
    int fields[6];
    TrialResults();
};

struct MachineResults : ResultState {
    int fields[5];
    int rank, stateFlags;
    MachineResults();
};

struct TrialModeDisplay {
    unsigned char state[RACE_MODE_SIZE(0xa4a4, 0x7490, 0xa4a4)];
    SolitaireGhost *input;
    int reserved;
    void setInput(SolitaireGhost *value) { input = value; }
    TrialModeDisplay();
    ~TrialModeDisplay();
};

struct TrialDynamics {
    unsigned char data[RACE_MODE_SIZE(0x48a80 - 0x3a6c0, 0x3fa80 - 0x316ac, 0x48e80 - 0x3aac0)];
    TrialDynamics();
};

struct MachineModeDisplay {
    unsigned char state[RACE_MODE_SIZE(0xa47c, 0x7468, 0xa47c)];
    MachineModeDisplay();
    ~MachineModeDisplay();
};

struct MachineDynamics {
    unsigned char data[RACE_MODE_SIZE(0x48a80 - 0x3a694, 0x3fa40 - 0x31680, 0x48e80 - 0x3aa94)];
    MachineDynamics();
};

class RaceTimeTrial : public SoloModeBase {
    int flags;
    GridIcons grid;
    TrialResults results;
    RetryModePause pause;
    ModeReplayPause replay;
    TrialModeDisplay display;
    TrialDynamics dynamics;
public:
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceTimeTrial(int flags);
    static RaceTimeTrial *create();
    static RaceTimeTrial *construct(void *memory);
    static const char *className();
};

struct FreeRunResults {
    int state;
    int timer;
    const unsigned int *dispatch;
    unsigned char data[0x60 - 12];
    explicit FreeRunResults(const unsigned int *);
    ~FreeRunResults();
    void setCourseName(const char *) __asm__("setCourseName__13ResultFreeRunPCc");
};

struct FreeRunModeDisplay {
    const int *dispatch;
    unsigned char state[RACE_MODE_SIZE(0xa47c, 0x7468, 0xa47c) - 4];
    FreeRunModeDisplay();
    ~FreeRunModeDisplay();
};

struct FreeRunDynamics {
    unsigned char data[RACE_MODE_SIZE(0x3a880 - 0x2c4c8, 0x31880 - 0x234b4, 0x3ac80 - 0x2c8c8)];
    FreeRunDynamics();
};

class RaceFreeRun : public SoloModeBase {
    FreeRunResults results;
    ModePause pause;
    ModeReplayPause replay;
    FreeRunModeDisplay display;
    FreeRunDynamics dynamics;

    struct GhostSlot {
        int state;
        enum Mode { Idle, Record, Playback } mode;
        void playback() { mode = Playback; }
    };
    GhostSlot *ghostSlot(int index) {
        unsigned offset = sizeof(RaceBasic) + index * 0x148 + 196;
        return reinterpret_cast<GhostSlot *>(reinterpret_cast<unsigned char *>(this) + offset);
    }
public:
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceFreeRun(const char *courseName) __asm__("__11RaceFreeRuni");
    static RaceFreeRun *create();
    static RaceFreeRun *construct(void *memory);
    static const char *className();
};

struct LicenseModePause {
    int state[2];
    const int *dispatch;
    unsigned char data[0x2d0 - 12];
    explicit LicenseModePause(const unsigned int *);
    ~LicenseModePause();
};

struct LicenseModeMusic {
    unsigned char data[0x9b8];
    LicenseModeMusic();
    ~LicenseModeMusic();
};

struct LicenseModeDisplay {
    unsigned char state[RACE_MODE_SIZE(0xa694, 0x7680, 0xa694)];
    SolitaireGhost *input;
    int reserved;
    LicenseModeDisplay();
    ~LicenseModeDisplay();
    void setInput(SolitaireGhost *value) { input = value; }
};

struct LicenseDynamics {
    unsigned char state[RACE_MODE_SIZE(0x3b440 - 0x2d064, 0x32400 - 0x24050, 0x3b840 - 0x2d464)];
    LicenseDynamics();
};

class RaceLicense : public SoloModeBase {
    LicenseModePause pause;
    ModeReplayPause replay;
    LicenseModeMusic bgm;
    LicenseModeDisplay display;
    LicenseDynamics dynamics;
public:
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceLicense();
    static RaceLicense *create();
    static RaceLicense *construct(void *memory);
};

class RaceMachineTest : public SoloModeBase {
    int flags;
    GridIcons grid;
    MachineResults results;
    RetryModePause pause;
    ModeReplayPause replay;
    MachineModeDisplay display;
    MachineDynamics dynamics;
public:
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceMachineTest(int flags);
    static RaceMachineTest *create();
    static RaceMachineTest *construct(void *memory);
    static const char *className();
};

class RaceChampionship : public SingleModeBase {
    GridIcons grid;
    ChampionshipResults results;
    ModePause pause;
    ModeReplayPause replay;
    SingleModeDynamics dynamics;
    unsigned char pad_champ_tail[0x24];
public:
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    RaceChampionship();
    static RaceChampionship *create();
    static RaceChampionship *construct(void *memory);
    static const char *className();
};
#endif

#undef RACE_MODE_SIZE

#endif
