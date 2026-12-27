#ifndef GT3_CORE_RTTI_TYPES_H
#define GT3_CORE_RTTI_TYPES_H

#include "core/graphics/tire_packet.h"

/* Synthesized GNU v2 C++ RTTI class hierarchy declarations. */

class AutomaticCamera;
class AutomountCamera;
class BitStreamBuffer;
class CameraBase;
class CameraGrooveMeter;
class CameraManager;
class CameraRotDamper;
class CarDataBase;
class CarEquipments;
class CarIconItem;
class CarIconMaker;
class CarInformation;
class CarSaveEquipments;
class CarSaveInformation;
class ComboutTransitionObject;
class Control;
class DataBlock;
class DelayFadeoutTransitionObject;
class DesignerCamera;
class DynamicEnvmapCamera;
class DynamicsConductor;
class DynamicsConductorBattle2P;
class DynamicsConductorBattleMP;
class DynamicsConductorFreePractice;
class DynamicsConductorFreeRun;
class DynamicsConductorLicense;
class DynamicsConductorMachineTest;
class DynamicsConductorSinglePlayer;
class DynamicsConductorTimeTrial;
class EngineSound;
class ErrorEventView;
class ExaminationDisplayer;
class FadeoutTransitionObject;
class FlareClass;
class GTSOUNDINSTRUMENT;
class GameObject;
class GameObjectController;
class GameObjectList;
class GarageCar;
class GarageCarList;
class GarageWheel;
class GarageWheelList;
class HeliCamera;
class IEEE1394Port;
class IOPLoadModuleBase;
class LicenseExaminationMessages;
class LicensePause;
class LicensePrize;
class LineoutTransitionObject;
class LoggerCamera;
class MatrixCamera;
class MenuCarCamera;
class MenuTireModel;
class MiniPrize;
class OnBoardCamera;
class PDIClientRpc;
class PSPort;
class ParticleManager;
class PasslineCamera;
class PauseBase;
class PortBase;
class PrizeBase;
class PrizeModelSetContext;
class RaceABMonitor;
class RaceArcade;
class RaceArcadeDemo;
class RaceArcadeDemoInformation;
class RaceArcadeInformation;
class RaceArcadeSingle;
class RaceBGMBase;
class RaceBGMPS2;
class RaceBackPanel;
class RaceBarMeter;
class RaceBase;
class RaceBasic;
class RaceBasicWithRaceDisplay;
class RaceBattleTachometer;
class RaceBoostmeter;
class RaceCameraBase;
class RaceCarIconDisplay;
class RaceCarModel;
class RaceChampionship;
class RaceChampionshipInformation;
class RaceDataBase;
class RaceDigitalSpeedmeter;
class RaceDisplay;
class RaceDisplayBase;
class RaceDisplayCheckPointEvent;
class RaceDisplayDiffEvent;
class RaceDisplayEventBase;
class RaceDisplayGeneralTimeEvent;
class RaceDisplayInformationEvent;
class RaceDisplayLapDiffEvent;
class RaceDisplayLapTimeEvent;
class RaceDisplayObjectBase;
class RaceDisplaySpeedEvent;
class RaceDisplayTimeDiffEvent;
class RaceEntryBase;
class RaceEntryCar;
class RaceEntryInformation;
class RaceEntryPS2;
class RaceEventDisplay;
class RaceEventQueue;
class RaceFreePractice;
class RaceFreeRun;
class RaceFreeRunDisplay;
class RaceFreeRunInformation;
class RaceGTmodeInformation;
class RaceGearDisplay;
class RaceIOPLoadModules;
class RaceIndicators;
class RaceInformation;
class RaceInput;
class RaceLapDisplay;
class RaceLapTime;
class RaceLapTimesDisplay;
class RaceLicense;
class RaceLicenseBGM;
class RaceLicenseDisplay;
class RaceLinkBattle;
class RaceLinkBattleInformation;
class RaceLinkBattleInput;
class RaceLinkBattleNodeInput;
class RaceMachineTest;
class RaceMachineTestInformation;
class RaceMenuButton;
class RaceMenuImageBlinkButton;
class RaceMenuImageChangeButton;
class RaceMenuLayer;
class RaceMenuWindow;
class RaceMessageDisplay;
class RaceMeterBase;
class RaceMiniMap;
class RaceModeDatabase;
class RaceOdometer;
class RaceOnboardSpeedmeter;
class RaceOnboardTachometer;
class RaceOrganization;
class RacePS2Base;
class RacePauseWithRetry;
class RaceRankDisplay;
class RaceRemoteTachometer;
class RaceReplayInformation;
class RaceReplayModeDisplay;
class RaceResultBase;
class RaceRoundMeter;
class RaceRoundMeterBase;
class RaceRoundTachometerBase;
class RaceSinglePlayer;
class RaceSinglePlayerInformation;
class RaceSolitaire;
class RaceSolitaireEntry;
class RaceSolitaireInformation;
class RaceSpeedDisplay;
class RaceSplitBattle;
class RaceSplitBattleInformation;
class RaceSplitDisplay;
class RaceSteeringDisplay;
class RaceTimeDisplay;
class RaceTimeTrial;
class RaceTimeTrialDisplay;
class RaceTireModel;
class RaceTirePacket;
class RaceTireWearDisplay;
class RaceValueDisplayBase;
class RegurationResult;
class ReplayOption;
class Result2PBattle;
class ResultArcade;
class ResultBar;
class ResultChampionship;
class ResultFreeRun;
class ResultImplementRecords;
class ResultLinkBattle;
class ResultMachineTest;
class ResultRankBar;
class ResultTermBar;
class ResultTimeTrial;
class ResultTitleBar;
class RigidBodyManager;
class SettingSerialize;
class SimpleCameraBase;
class StartingCamera;
class SteeringPSPort;
class StringsDataBase;
class TimeTrialExaminationMessages;
class TireModelBase;
class TransitionObject;
class USBSteeringPort;
class VariableCameraBase;
class ZoomupCamera;
class _UnitArenaBase;
class mpegif;
class pdi1394;
template <int N0> class RaceBattleInformationT;
template <int N0> class RaceBattleT;
template <unsigned int N0> class UnitArena;
namespace AutomobileControlRecord {
    class Manager;
    class Recorder;
} /* namespace AutomobileControlRecord */
namespace CarModel {
    class Callback;
} /* namespace CarModel */
namespace ModelSet {
    class Callback;
} /* namespace ModelSet */
namespace Serialize {
    class Base;
} /* namespace Serialize */
namespace gt2k_game {
    class GameStatus;
} /* namespace gt2k_game */
namespace gt2k_menu {
    class ArcadeControl;
    class ArcadeRender;
    class ArcadeTrophyControl;
    class Arrow;
    class BoolItem;
    class Button;
    class ButtonList;
    class CalibrationItem;
    class CallbackItem;
    class CallbackText;
    class Car;
    class CarGetControl;
    class CarGetMenuCamera;
    class CarGetMessageItem;
    class CarGoodsButtonList;
    class ChampionShipTrophyItem;
    class CircleGauge;
    class ColorBox;
    class CommentChangeMenu;
    class CommentChangeWorkingMenu;
    class CommentMenu;
    class ConcurrentButton;
    class ConfirmMenu;
    class ConnectStatus;
    class ConsolationControl;
    class ControlBase;
    class ControlBaseWithPageManager;
    class CopyMenu;
    class CopyWorkingMenu;
    class Cross;
    class DealerButtonList;
    class DecayItem;
    class DecideEffect;
    class DeleteMenu;
    class DeleteWorkingMenu;
    class Drawable;
    class EventHider;
    class EventNameItem;
    class EventStatusButtonObject;
    class EventStatusObject;
    class FlashItem;
    class FormatWorkingMenu;
    class FreeAgent;
    class FreeButton;
    class GTmodeTrophyControl;
    class GarageButton;
    class GarageButtonList;
    class GearChart;
    class GoodiesButtonList;
    class GtmodeControl;
    class GtmodeRender;
    class HandicapItem;
    class IconView;
    class Image;
    class Ipic;
    class IpicArchive;
    class Item;
    class KeyConfigItem;
    class LevelButtonList;
    class LicenseGetControl;
    class LoadMenu;
    class LoadWorkingMenu;
    class LoggerControl;
    class LoggerGraphMap;
    class LoggerGraphRoot;
    class LoggerInput;
    class LoggerMapCourse;
    class LoggerPage;
    class LoggerProgressBar;
    class LoggerRaceGraph;
    class LoggerRaceReplay;
    class LoggerRender;
    class LoggerReplay;
    class LoggerReplayControl;
    class LoggerReplayRoot;
    class LoggerRoot;
    class LoggerSector;
    class LoggerTop;
    class LoggerTrackInfo;
    class MagScrBegin;
    class MagScrEnd;
    class MapButton;
    class MapButtonList;
    class MemorycardBestlapReplayFile;
    class MemorycardCancelItem;
    class MemorycardControl;
    class MemorycardDamageFile;
    class MemorycardDeletedFile;
    class MemorycardDemoFileManager;
    class MemorycardDummyFile;
    class MemorycardErrorDialog;
    class MemorycardFile;
    class MemorycardFileList;
    class MemorycardFileManager;
    class MemorycardFileManagerBase;
    class MemorycardFormatDialog;
    class MemorycardGT3File;
    class MemorycardGameFile;
    class MemorycardLayerMenu;
    class MemorycardLayerMenuItem;
    class MemorycardMenu;
    class MemorycardMenuItem;
    class MemorycardMenuItemItem;
    class MemorycardNoSpaceDialog;
    class MemorycardOperationMenu;
    class MemorycardOtherPS2File;
    class MemorycardPS1File;
    class MemorycardPS2File;
    class MemorycardReadErrorDialog;
    class MemorycardReplayFile;
    class MemorycardSettingFile;
    class MemorycardSlotMenu;
    class MemorycardWarningControl;
    class MemorycardWriteErrorDialog;
    class MemorycardWriteProtectDialog;
    class MiniCursor;
    class MiniPrizeControlBase;
    class MovieControl;
    class MovieRender;
    class MpegImage;
    class MultiButton;
    class NameEntryControl;
    class NotCarGetControl;
    class Object;
    class OilChangeCylinder;
    class OptionControl;
    class OverwriteMenu;
    class PageManager;
    class PlayList;
    class PlayListBox;
    class PlayModeBox;
    class PlayMusicBox;
    class PlayMusicBoxPop;
    class Pointer;
    class PrizeControlBase;
    class PrizeCounter;
    class PrizeCounterControlItem;
    class PrizeCounterRemainItem;
    class PrizeCounterShadowItem;
    class RawAnimScroll;
    class RawAnimation;
    class RawCheckBox;
    class RawLabel;
    class RawList;
    class RawListFixed;
    class RawListH;
    class RawListHFixed;
    class RawListHPos;
    class RawListHSize;
    class RawListItem;
    class RawListItemFixed;
    class RawListV;
    class RawListVFixed;
    class RawListVPos;
    class RawListVSize;
    class RawScrollBar;
    class RawWindow;
    class RecordsButton;
    class RecordsButtonList;
    class RecordsControl;
    class RecordsMenuArg;
    class RecordsMenuArgCompulsory;
    class RecordsMenuArgFreeTT;
    class RecordsMenuArgLicense;
    class RecordsMenuArgMachinetest;
    class RecordsMenuArgMaxSpeed;
    class RecordsMenuArg_0_1000;
    class RecordsMenuArg_0_400;
    class Rectangle;
    class RenderBase;
    class SaveMenu;
    class SaveWorkingMenu;
    class ScrollBar;
    class SelectBox;
    class SettingControl;
    class ShortmenuControl;
    class ShortmenuLicenseControl;
    class ShortmenuLicenseRender;
    class ShortmenuRender;
    class Slider;
    class SliderItem;
    class SmartCarIndex;
    class SmartCourseIndex;
    class SmartIndexDoubleRange;
    class SmartSkipIndex;
    class String;
    class TextBox;
    class TopButton;
    class TopButtonList;
    class Transitive;
    class TransitiveEX;
    class TrophyGetControl;
    class TrophyItem;
    class TumbleCar;
    class WheelButton;
    class WheelButtonList;
    class WheelShopButton;
    class WheelShopButtonList;
    class WorkingMenu;
    class pCell;
    class pList;
    template <class T0> class Cell;
    template <class T0> class List;
    template <class T0> class SmartIndexT;
} /* namespace gt2k_menu */
namespace pdistd {
    class PrintFormatTargetBase;
} /* namespace pdistd */

class GameObject {
public:
    virtual void _rtti_key();
};

class GameObjectList : public ::GameObject {
public:
    virtual void _rtti_key();
};

class GameObjectController : public ::GameObjectList {
public:
    virtual void _rtti_key();
};

class TransitionObject : public ::GameObject {
public:
    virtual void _rtti_key();
};

class ComboutTransitionObject : public ::TransitionObject {
public:
    virtual void _rtti_key();
};

class LineoutTransitionObject : public ::TransitionObject {
public:
    virtual void _rtti_key();
};

class DelayFadeoutTransitionObject : public ::TransitionObject {
public:
    virtual void _rtti_key();
};

class FadeoutTransitionObject : public ::TransitionObject {
public:
    virtual void _rtti_key();
};

namespace gt2k_menu {
    class PrizeCounter {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardFileManagerBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardFileManager : public ::gt2k_menu::MemorycardFileManagerBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardDemoFileManager : public ::gt2k_menu::MemorycardFileManagerBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RecordsMenuArg {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RecordsMenuArgMachinetest : public ::gt2k_menu::RecordsMenuArg {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RecordsMenuArgMaxSpeed : public ::gt2k_menu::RecordsMenuArgMachinetest {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RecordsMenuArg_0_1000 : public ::gt2k_menu::RecordsMenuArgMachinetest {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RecordsMenuArg_0_400 : public ::gt2k_menu::RecordsMenuArgMachinetest {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RecordsMenuArgLicense : public ::gt2k_menu::RecordsMenuArg {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RecordsMenuArgFreeTT : public ::gt2k_menu::RecordsMenuArg {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RecordsMenuArgCompulsory : public ::gt2k_menu::RecordsMenuArg {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

class RaceResultBase {
public:
    virtual void _rtti_key();
};

class ResultArcade : public ::RaceResultBase {
public:
    virtual void _rtti_key();
};

class ResultChampionship : public ::ResultArcade {
public:
    virtual void _rtti_key();
};

class ResultImplementRecords : public ::RaceResultBase {
public:
    virtual void _rtti_key();
};

class ResultMachineTest : public ::ResultImplementRecords {
public:
    virtual void _rtti_key();
};

class ResultTimeTrial : public ::ResultImplementRecords {
public:
    virtual void _rtti_key();
};

class ResultFreeRun : public ::ResultImplementRecords {
public:
    virtual void _rtti_key();
};

class ResultLinkBattle : public ::ResultArcade {
public:
    virtual void _rtti_key();
};

class Result2PBattle : public ::ResultArcade {
public:
    virtual void _rtti_key();
};

class RaceEntryBase {
public:
    virtual void _rtti_key();
};

class RaceEntryCar {
public:
    virtual void _rtti_key();
};

class RaceEventQueue {
public:
    virtual void _rtti_key();
};

class RaceInformation {
public:
    virtual void _rtti_key();
};

class RaceOrganization {
public:
    virtual void _rtti_key();
};

class RaceLapTime {
public:
    virtual void _rtti_key();
};

class RaceBase : public ::GameObject {
public:
    virtual void _rtti_key();
};

class RacePS2Base : public ::RaceBase {
public:
    virtual void _rtti_key();
};

class RaceEntryPS2 : public ::RaceEntryBase {
public:
    virtual void _rtti_key();
};

class RaceBasic : public ::RacePS2Base {
public:
    virtual void _rtti_key();
};

class RaceBasicWithRaceDisplay : public ::RaceBasic {
public:
    virtual void _rtti_key();
};

class RaceSinglePlayer : public ::RaceBasicWithRaceDisplay {
public:
    virtual void _rtti_key();
};

class RaceSinglePlayerInformation : public ::RaceInformation {
public:
    virtual void _rtti_key();
};

class RaceArcade : public ::RaceSinglePlayer {
public:
    virtual void _rtti_key();
};

class RaceArcadeSingle : public ::RaceArcade {
public:
    virtual void _rtti_key();
};

class RaceArcadeInformation : public ::RaceSinglePlayerInformation {
public:
    virtual void _rtti_key();
};

class RaceArcadeDemo : public ::RaceArcade {
public:
    virtual void _rtti_key();
};

class RaceArcadeDemoInformation : public ::RaceArcadeInformation {
public:
    virtual void _rtti_key();
};

class RaceFreePractice : public ::RaceSinglePlayer {
public:
    virtual void _rtti_key();
};

template <int N0>
class RaceBattleT : public ::RaceBasic {
public:
    virtual void _rtti_key();
};

class RaceSplitBattle : public ::RaceBattleT<2> {
public:
    virtual void _rtti_key();
};

template <int N0>
class RaceBattleInformationT : public ::RaceInformation {
public:
    virtual void _rtti_key();
};

class RaceSplitBattleInformation : public ::RaceBattleInformationT<2> {
public:
    virtual void _rtti_key();
};

class RaceLinkBattle : public ::RaceBattleT<8> {
public:
    virtual void _rtti_key();
};

class RaceLinkBattleInformation : public ::RaceBattleInformationT<8> {
public:
    virtual void _rtti_key();
};

class RaceSolitaire : public ::RaceBasic {
public:
    virtual void _rtti_key();
};

class RaceSolitaireInformation : public ::RaceInformation {
public:
    virtual void _rtti_key();
};

class RaceSolitaireEntry : public ::RaceEntryPS2 {
public:
    virtual void _rtti_key();
};

class RaceTimeTrial : public ::RaceSolitaire {
public:
    virtual void _rtti_key();
};

class RaceFreeRun : public ::RaceSolitaire {
public:
    virtual void _rtti_key();
};

class RaceFreeRunInformation : public ::RaceSolitaireInformation {
public:
    virtual void _rtti_key();
};

class RaceLicense : public ::RaceSolitaire {
public:
    virtual void _rtti_key();
};

class ExaminationDisplayer {
public:
    virtual void _rtti_key();
};

class TimeTrialExaminationMessages : public ::ExaminationDisplayer {
public:
    virtual void _rtti_key();
};

class LicenseExaminationMessages : public ::ExaminationDisplayer {
public:
    virtual void _rtti_key();
};

class RaceMachineTest : public ::RaceSolitaire {
public:
    virtual void _rtti_key();
};

class RaceMachineTestInformation : public ::RaceInformation {
public:
    virtual void _rtti_key();
};

class RaceReplayInformation : public ::RaceInformation {
public:
    virtual void _rtti_key();
};

class RaceChampionship : public ::RaceSinglePlayer {
public:
    virtual void _rtti_key();
};

class RaceGTmodeInformation : public ::RaceInformation {
public:
    virtual void _rtti_key();
};

class RaceChampionshipInformation : public ::RaceGTmodeInformation {
public:
    virtual void _rtti_key();
};

class RaceDisplayEventBase {
public:
    virtual void _rtti_key();
};

class RaceDisplayInformationEvent : public ::RaceDisplayEventBase {
public:
    virtual void _rtti_key();
};

class RaceDisplaySpeedEvent : public ::RaceDisplayEventBase {
public:
    virtual void _rtti_key();
};

class RaceDisplayDiffEvent : public ::RaceDisplayEventBase {
public:
    virtual void _rtti_key();
};

class RaceDisplayLapTimeEvent : public ::RaceDisplayEventBase {
public:
    virtual void _rtti_key();
};

class RaceDisplayCheckPointEvent : public ::RaceDisplayLapTimeEvent {
public:
    virtual void _rtti_key();
};

class RaceDisplayBase {
public:
    virtual void _rtti_key();
};

class RaceDisplay : public ::RaceDisplayBase {
public:
    virtual void _rtti_key();
};

class RaceTimeTrialDisplay : public ::RaceDisplay {
public:
    virtual void _rtti_key();
};

class RaceFreeRunDisplay : public ::RaceDisplay {
public:
    virtual void _rtti_key();
};

class RaceLicenseDisplay : public ::RaceDisplay {
public:
    virtual void _rtti_key();
};

class RaceSplitDisplay : public ::RaceDisplayBase {
public:
    virtual void _rtti_key();
};

class RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceReplayModeDisplay : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceCarIconDisplay : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceTireWearDisplay : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceSteeringDisplay : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceABMonitor : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceBackPanel : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceIndicators : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceEventDisplay : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceMessageDisplay : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceLapTimesDisplay : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceValueDisplayBase : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceSpeedDisplay : public ::RaceValueDisplayBase {
public:
    virtual void _rtti_key();
};

class RaceTimeDisplay : public ::RaceValueDisplayBase {
public:
    virtual void _rtti_key();
};

class RaceGearDisplay : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceOdometer : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceDigitalSpeedmeter : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceRankDisplay : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceLapDisplay : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class FlareClass {
public:
    virtual void _rtti_key();
};

class RaceMeterBase : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class RaceBarMeter : public ::RaceMeterBase {
public:
    virtual void _rtti_key();
};

class RaceRoundMeterBase : public ::RaceMeterBase {
public:
    virtual void _rtti_key();
};

class RaceRoundMeter : public ::RaceRoundMeterBase {
public:
    virtual void _rtti_key();
};

class RaceBattleTachometer : public ::RaceMeterBase {
public:
    virtual void _rtti_key();
};

class RaceRoundTachometerBase : public ::RaceMeterBase {
public:
    virtual void _rtti_key();
};

class RaceRemoteTachometer : public ::RaceRoundTachometerBase {
public:
    virtual void _rtti_key();
};

class RaceOnboardTachometer : public ::RaceRoundTachometerBase {
public:
    virtual void _rtti_key();
};

class RaceOnboardSpeedmeter : public ::RaceRoundMeter {
public:
    virtual void _rtti_key();
};

class RaceBoostmeter : public ::RaceRoundMeterBase {
public:
    virtual void _rtti_key();
};

class RaceMiniMap : public ::RaceDisplayObjectBase {
public:
    virtual void _rtti_key();
};

class ParticleManager {
public:
    virtual void _rtti_key();
};

class RigidBodyManager {
public:
    virtual void _rtti_key();
};

class PauseBase {
public:
    virtual void _rtti_key();
};

class RacePauseWithRetry : public ::PauseBase {
public:
    virtual void _rtti_key();
};

class LicensePause : public ::RacePauseWithRetry {
public:
    virtual void _rtti_key();
};

class RaceBGMBase {
public:
    virtual void _rtti_key();
};

class RaceBGMPS2 : public ::RaceBGMBase {
public:
    virtual void _rtti_key();
};

class RaceLicenseBGM : public ::RaceBGMPS2 {
public:
    virtual void _rtti_key();
};

class RaceCarModel {
public:
    virtual void _rtti_key();
};

class CarIconMaker : public ::GameObject {
public:
    virtual void _rtti_key();
};

class ErrorEventView {
public:
    virtual void _rtti_key();
};

class RaceMenuButton {
public:
    virtual void _rtti_key();
};

class RaceMenuImageBlinkButton : public ::RaceMenuButton {
public:
    virtual void _rtti_key();
};

class RaceMenuImageChangeButton : public ::RaceMenuButton {
public:
    virtual void _rtti_key();
};

class RaceMenuLayer {
public:
    virtual void _rtti_key();
};

class ReplayOption : public ::RaceMenuLayer {
public:
    virtual void _rtti_key();
};

class RaceMenuWindow : public ::RaceMenuLayer {
public:
    virtual void _rtti_key();
};

class ResultBar : public ::RaceMenuWindow {
public:
    virtual void _rtti_key();
};

class ResultRankBar : public ::ResultBar {
public:
    virtual void _rtti_key();
};

class ResultTermBar : public ::ResultBar {
public:
    virtual void _rtti_key();
};

class ResultTitleBar : public ::ResultBar {
public:
    virtual void _rtti_key();
};

namespace gt2k_menu {
    class PageManager {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerPage : public ::gt2k_menu::PageManager {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class Object {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class TumbleCar : public ::gt2k_menu::Object {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MagScrEnd : public ::gt2k_menu::Object {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MagScrBegin : public ::gt2k_menu::Object {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class FreeAgent : public ::gt2k_menu::Object {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    template <class T0>
    class SmartIndexT {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class SmartSkipIndex : public ::gt2k_menu::SmartIndexT<int> {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class SmartCarIndex : public ::gt2k_menu::SmartSkipIndex {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class SmartCourseIndex : public ::gt2k_menu::SmartSkipIndex {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class SmartIndexDoubleRange : public ::gt2k_menu::SmartIndexT<int> {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RenderBase : public ::GameObject {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ArcadeRender : public ::gt2k_menu::RenderBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class GtmodeRender : public ::gt2k_menu::RenderBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MovieRender : public ::gt2k_menu::RenderBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ShortmenuRender : public ::gt2k_menu::RenderBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ShortmenuLicenseRender : public ::gt2k_menu::RenderBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerRender : public ::gt2k_menu::RenderBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ArcadeControl : public ::gt2k_menu::ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class GtmodeControl : public ::gt2k_menu::ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class NameEntryControl : public ::gt2k_menu::ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MovieControl : public ::gt2k_menu::ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ShortmenuControl : public ::gt2k_menu::ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ShortmenuLicenseControl : public ::gt2k_menu::ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerControl : public ::gt2k_menu::ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ControlBaseWithPageManager : public ::gt2k_menu::ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MiniPrizeControlBase : public ::gt2k_menu::ControlBaseWithPageManager {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ConsolationControl : public ::gt2k_menu::MiniPrizeControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class GTmodeTrophyControl : public ::gt2k_menu::MiniPrizeControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ArcadeTrophyControl : public ::gt2k_menu::MiniPrizeControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class PrizeControlBase : public ::gt2k_menu::ControlBaseWithPageManager {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LicenseGetControl : public ::gt2k_menu::PrizeControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class TrophyGetControl : public ::gt2k_menu::PrizeControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class NotCarGetControl : public ::gt2k_menu::ControlBaseWithPageManager {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class CarGetControl : public ::gt2k_menu::ControlBaseWithPageManager {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class OptionControl : public ::gt2k_menu::ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardControl : public ::gt2k_menu::ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardWarningControl : public ::gt2k_menu::ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class SettingControl : public ::gt2k_menu::ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RecordsControl : public ::gt2k_menu::ControlBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class IpicArchive {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class Ipic {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class Drawable : public ::gt2k_menu::Object {
    public:
        unsigned char _rtti_pad[172];
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class Transitive : public ::gt2k_menu::Drawable {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class TransitiveEX : public ::gt2k_menu::Transitive {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class EventStatusButtonObject : public ::gt2k_menu::Transitive {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class Car : public ::gt2k_menu::Transitive {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class CallbackItem : public ::gt2k_menu::Transitive {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class DecideEffect : public ::gt2k_menu::Transitive {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class Rectangle : public ::gt2k_menu::Transitive {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class Image : public ::gt2k_menu::Rectangle {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class Item : public ::gt2k_menu::Image {
    public:
        unsigned char _rtti_pad[80];
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class FlashItem : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ConnectStatus : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class SelectBox : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MiniCursor : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class CircleGauge : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class OilChangeCylinder : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class EventStatusObject : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    /* The real class is in core/menu/event_hider.h, and its unit makes the type function. */
    class EventHider {
    public:
        void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class DecayItem : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class HandicapItem : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class PrizeCounterRemainItem : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class PrizeCounterControlItem : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class PrizeCounterShadowItem : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class CalibrationItem : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class KeyConfigItem : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class TrophyItem : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ChampionShipTrophyItem : public ::gt2k_menu::TrophyItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class CarGetMessageItem : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class EventNameItem : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

class CarIconItem : public ::gt2k_menu::Item {
public:
    virtual void _rtti_key();
};

namespace gt2k_menu {
    class Arrow : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class Pointer : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class SliderItem : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ScrollBar : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class TextBox : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class BoolItem : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ColorBox : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class GearChart : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class CallbackText : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MpegImage : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class Cross : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class String : public ::gt2k_menu::Transitive {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawAnimation : public ::gt2k_menu::Object {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawAnimScroll : public ::gt2k_menu::RawAnimation {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawWindow : public ::gt2k_menu::Item {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class PlayListBox : public ::gt2k_menu::RawWindow {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerTop : public ::gt2k_menu::RawWindow {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerProgressBar : public ::gt2k_menu::RawWindow {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerReplay : public ::gt2k_menu::RawWindow {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerRoot : public ::gt2k_menu::RawWindow {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerGraphRoot : public ::gt2k_menu::RawWindow {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerRaceGraph : public ::gt2k_menu::RawWindow {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerGraphMap : public ::gt2k_menu::RawWindow {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerReplayRoot : public ::gt2k_menu::RawWindow {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerRaceReplay : public ::gt2k_menu::RawWindow {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerMapCourse : public ::gt2k_menu::RawWindow {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawListItem : public ::gt2k_menu::RawWindow {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawCheckBox : public ::gt2k_menu::RawListItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawLabel : public ::gt2k_menu::RawListItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawList : public ::gt2k_menu::RawListItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class PlayList : public ::gt2k_menu::RawList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class PlayModeBox : public ::gt2k_menu::RawList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class PlayMusicBox : public ::gt2k_menu::RawList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class PlayMusicBoxPop : public ::gt2k_menu::PlayMusicBox {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerReplayControl : public ::gt2k_menu::RawList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerSector : public ::gt2k_menu::RawList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawListV : public ::gt2k_menu::RawList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawListVSize : public ::gt2k_menu::RawListV {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawListVPos : public ::gt2k_menu::RawListV {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawListVFixed : public ::gt2k_menu::RawListV {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawListH : public ::gt2k_menu::RawList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawListHSize : public ::gt2k_menu::RawListH {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawListHPos : public ::gt2k_menu::RawListH {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawListHFixed : public ::gt2k_menu::RawListH {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawListFixed : public ::gt2k_menu::RawList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawListItemFixed : public ::gt2k_menu::RawListItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoggerTrackInfo : public ::gt2k_menu::RawListItemFixed {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RawScrollBar : public ::gt2k_menu::RawWindow {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

class RaceDisplayGeneralTimeEvent : public ::RaceDisplayDiffEvent {
public:
    virtual void _rtti_key();
};

class RaceDisplayLapDiffEvent : public ::RaceDisplayDiffEvent {
public:
    virtual void _rtti_key();
};

class DynamicsConductor {
public:
    virtual void _rtti_key();
};

class DynamicsConductorBattle2P : public ::DynamicsConductor {
public:
    virtual void _rtti_key();
};

class DynamicsConductorBattleMP : public ::DynamicsConductor {
public:
    virtual void _rtti_key();
};

class DynamicsConductorMachineTest : public ::DynamicsConductor {
public:
    virtual void _rtti_key();
};

class DynamicsConductorLicense : public ::DynamicsConductor {
public:
    virtual void _rtti_key();
};

class DynamicsConductorFreeRun : public ::DynamicsConductor {
public:
    virtual void _rtti_key();
};

class DynamicsConductorTimeTrial : public ::DynamicsConductor {
public:
    virtual void _rtti_key();
};

class DynamicsConductorFreePractice : public ::DynamicsConductor {
public:
    virtual void _rtti_key();
};

class RaceDisplayTimeDiffEvent : public ::RaceDisplayDiffEvent {
public:
    virtual void _rtti_key();
};

class DynamicsConductorSinglePlayer : public ::DynamicsConductor {
public:
    virtual void _rtti_key();
};

namespace AutomobileControlRecord {
    class Manager {
    public:
        virtual void _rtti_key();
    };
} /* namespace AutomobileControlRecord */

namespace AutomobileControlRecord {
    class Recorder {
    public:
        virtual void _rtti_key();
    };
} /* namespace AutomobileControlRecord */

class CameraRotDamper {
public:
    virtual void _rtti_key();
};

class CameraGrooveMeter {
public:
    virtual void _rtti_key();
};

class CameraBase {
public:
    virtual void _rtti_key();
};

class DynamicEnvmapCamera : public ::CameraBase {
public:
    virtual void _rtti_key();
};

class VariableCameraBase : public ::CameraBase {
public:
    virtual void _rtti_key();
};

class OnBoardCamera : public ::VariableCameraBase {
public:
    virtual void _rtti_key();
};

class DesignerCamera : public ::OnBoardCamera {
public:
    virtual void _rtti_key();
};

class PasslineCamera : public ::VariableCameraBase {
public:
    virtual void _rtti_key();
};

class StartingCamera : public ::PasslineCamera {
public:
    virtual void _rtti_key();
};

class AutomaticCamera : public ::VariableCameraBase {
public:
    virtual void _rtti_key();
};

class AutomountCamera : public ::VariableCameraBase {
public:
    virtual void _rtti_key();
};

class LoggerCamera : public ::VariableCameraBase {
public:
    virtual void _rtti_key();
};

class HeliCamera : public ::AutomountCamera {
public:
    virtual void _rtti_key();
};

class MatrixCamera : public ::VariableCameraBase {
public:
    virtual void _rtti_key();
};

class ZoomupCamera : public ::VariableCameraBase {
public:
    virtual void _rtti_key();
};

class RaceCameraBase : public ::CameraBase {
public:
    virtual void _rtti_key();
};

class CameraManager : public ::RaceCameraBase {
public:
    virtual void _rtti_key();
};

class MenuCarCamera : public ::CameraBase {
public:
    virtual void _rtti_key();
};

namespace gt2k_menu {
    class CarGetMenuCamera : public ::MenuCarCamera {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

class SimpleCameraBase : public ::CameraBase {
public:
    virtual void _rtti_key();
};

class TireModelBase {
public:
    virtual void _rtti_key();
};

class RaceTireModel : public ::TireModelBase {
public:
    virtual void _rtti_key();
};

class RaceTirePacket : public ::TirePacket {
public:
    class Callback;
    virtual void _rtti_key();
    virtual ~RaceTirePacket();
};

class MenuTireModel : public ::TireModelBase {
public:
    virtual void _rtti_key();
};

namespace ModelSet {
    class Callback {
    public:
        virtual void _rtti_key();
    };
} /* namespace ModelSet */

namespace CarModel {
    class Callback : public ::ModelSet::Callback {
    public:
        virtual void _rtti_key();
    };
} /* namespace CarModel */

class RaceTirePacket::Callback : public ::ModelSet::Callback {
public:
    virtual void _rtti_key();
};

class PrizeBase {
public:
    virtual void _rtti_key();
};

class MiniPrize : public ::PrizeBase {
public:
    virtual void _rtti_key();
};

class LicensePrize : public ::MiniPrize {
public:
    virtual void _rtti_key();
};

class PrizeModelSetContext {
public:
    virtual void _rtti_key();
};

class GTSOUNDINSTRUMENT {
public:
    virtual void _rtti_key();
};

class EngineSound : public ::GTSOUNDINSTRUMENT {
public:
    virtual void _rtti_key();
};

class _UnitArenaBase {
public:
    virtual void _rtti_key();
};

template <unsigned int N0>
class UnitArena : public ::_UnitArenaBase {
public:
    virtual void _rtti_key();
};

class Control {
public:
    virtual void _rtti_key();
};

class RaceInput : public ::Control {
public:
    virtual void _rtti_key();
};

namespace gt2k_menu {
    class LoggerInput : public ::RaceInput {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

class RaceLinkBattleNodeInput : public ::RaceInput {
public:
    virtual void _rtti_key();
};

class RaceLinkBattleInput : public ::RaceInput {
public:
    virtual void _rtti_key();
};

class PortBase {
public:
    virtual void _rtti_key();
};

class IEEE1394Port : public ::PortBase {
public:
    virtual void _rtti_key();
};

class PSPort : public ::PortBase {
public:
    virtual void _rtti_key();
};

class SteeringPSPort : public ::PortBase {
public:
    virtual void _rtti_key();
};

class USBSteeringPort : public ::PortBase {
public:
    virtual void _rtti_key();
};

class CarDataBase {
public:
    virtual void _rtti_key();
};

class StringsDataBase {
public:
    virtual void _rtti_key();
};

class DataBlock {
public:
    virtual void _rtti_key();
};

class CarSaveEquipments {
public:
    unsigned char _rtti_pad[464];
};

class CarEquipments : public ::CarSaveEquipments, public ::CarDataBase {
public:
    unsigned char _rtti_pad[20];
    virtual void _rtti_key();
};

class RaceEntryInformation : public ::CarEquipments {
public:
    virtual void _rtti_key();
};

class CarSaveInformation {
};

class CarInformation : public ::CarEquipments, public ::CarSaveInformation {
public:
    double _rtti_align;
    virtual void _rtti_key();
};

class RaceDataBase : public ::CarDataBase {
public:
    virtual void _rtti_key();
};

class RaceModeDatabase {
public:
    virtual void _rtti_key();
};

class RegurationResult {
public:
    virtual void _rtti_key();
};

namespace gt2k_menu {
    class pList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    template <class T0>
    class List : public ::gt2k_menu::pList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardFileList : public ::gt2k_menu::List< ::gt2k_menu::MemorycardFile> {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ButtonList : public ::gt2k_menu::Drawable, public ::gt2k_menu::List< ::gt2k_menu::Button> {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class GoodiesButtonList : public ::gt2k_menu::ButtonList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LevelButtonList : public ::gt2k_menu::ButtonList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class TopButtonList : public ::gt2k_menu::ButtonList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class DealerButtonList : public ::gt2k_menu::ButtonList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class CarGoodsButtonList : public ::gt2k_menu::ButtonList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RecordsButtonList : public ::gt2k_menu::ButtonList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MapButtonList : public ::gt2k_menu::ButtonList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class WheelShopButtonList : public ::gt2k_menu::ButtonList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class GarageButtonList : public ::gt2k_menu::ButtonList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class WheelButtonList : public ::gt2k_menu::ButtonList {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

class GarageWheelList : public ::gt2k_menu::List< ::GarageWheel> {
public:
    virtual void _rtti_key();
};

class GarageCarList : public ::gt2k_menu::List< ::GarageCar> {
public:
    virtual void _rtti_key();
};

namespace gt2k_menu {
    class pCell {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    template <class T0>
    class Cell : public ::gt2k_menu::pCell {
    public:
        unsigned char _rtti_pad[8];
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardFile : public ::gt2k_menu::Cell< ::gt2k_menu::MemorycardFile> {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardDummyFile : public ::gt2k_menu::MemorycardFile {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardDeletedFile : public ::gt2k_menu::MemorycardDummyFile {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardDamageFile : public ::gt2k_menu::MemorycardFile {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardPS2File : public ::gt2k_menu::MemorycardFile {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardGT3File : public ::gt2k_menu::MemorycardPS2File {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardSettingFile : public ::gt2k_menu::MemorycardGT3File {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardBestlapReplayFile : public ::gt2k_menu::MemorycardGT3File {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardReplayFile : public ::gt2k_menu::MemorycardGT3File {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardGameFile : public ::gt2k_menu::MemorycardGT3File {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardOtherPS2File : public ::gt2k_menu::MemorycardPS2File {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardPS1File : public ::gt2k_menu::MemorycardFile {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardMenuItem : public ::gt2k_menu::Cell< ::gt2k_menu::MemorycardMenuItem> {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardMenuItemItem : public ::gt2k_menu::MemorycardMenuItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardLayerMenuItem : public ::gt2k_menu::MemorycardMenuItemItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardMenu : public ::gt2k_menu::MemorycardMenuItem, public ::gt2k_menu::List< ::gt2k_menu::MemorycardMenuItem> {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardLayerMenu : public ::gt2k_menu::MemorycardMenu {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoadMenu : public ::gt2k_menu::MemorycardLayerMenuItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class CommentMenu : public ::gt2k_menu::MemorycardLayerMenuItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class OverwriteMenu : public ::gt2k_menu::CommentMenu {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class SaveMenu : public ::gt2k_menu::CommentMenu {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class CommentChangeMenu : public ::gt2k_menu::CommentMenu {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class DeleteMenu : public ::gt2k_menu::MemorycardLayerMenuItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class CopyMenu : public ::gt2k_menu::MemorycardLayerMenuItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardOperationMenu : public ::gt2k_menu::MemorycardLayerMenu {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class LoadWorkingMenu : public ::gt2k_menu::MemorycardLayerMenuItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class SaveWorkingMenu : public ::gt2k_menu::MemorycardLayerMenuItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class CommentChangeWorkingMenu : public ::gt2k_menu::MemorycardLayerMenuItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class DeleteWorkingMenu : public ::gt2k_menu::MemorycardLayerMenuItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class CopyWorkingMenu : public ::gt2k_menu::MemorycardLayerMenuItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ConfirmMenu : public ::gt2k_menu::MemorycardLayerMenu {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardSlotMenu : public ::gt2k_menu::MemorycardLayerMenuItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class WorkingMenu : public ::gt2k_menu::MemorycardLayerMenuItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class FormatWorkingMenu : public ::gt2k_menu::MemorycardLayerMenuItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardFormatDialog : public ::gt2k_menu::MemorycardLayerMenu {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardErrorDialog : public ::gt2k_menu::MemorycardLayerMenu {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardWriteProtectDialog : public ::gt2k_menu::MemorycardErrorDialog {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardNoSpaceDialog : public ::gt2k_menu::MemorycardErrorDialog {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardWriteErrorDialog : public ::gt2k_menu::MemorycardErrorDialog {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardReadErrorDialog : public ::gt2k_menu::MemorycardErrorDialog {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MemorycardCancelItem : public ::gt2k_menu::MemorycardMenuItemItem {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class Button : public ::gt2k_menu::Item, public ::gt2k_menu::Cell< ::gt2k_menu::Button> {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class TopButton : public ::gt2k_menu::Button {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class RecordsButton : public ::gt2k_menu::Button {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MapButton : public ::gt2k_menu::Button {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class WheelShopButton : public ::gt2k_menu::Button {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class GarageButton : public ::gt2k_menu::Button {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class WheelButton : public ::gt2k_menu::Button {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class ConcurrentButton {
    public:
        void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class FreeButton {
    public:
        void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class MultiButton {
    public:
        void _rtti_key();
    };
} /* namespace gt2k_menu */

namespace gt2k_menu {
    class Slider : public ::gt2k_menu::Button {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_menu */

class GarageCar : public ::gt2k_menu::Cell< ::GarageCar>, public ::CarInformation {
public:
    virtual void _rtti_key();
};

class GarageWheel : public ::gt2k_menu::Cell< ::GarageWheel> {
public:
    virtual void _rtti_key();
};

namespace Serialize {
    class Base {
    public:
        virtual void _rtti_key();
    };
} /* namespace Serialize */

namespace gt2k_game {
    class GameStatus : public ::Serialize::Base {
    public:
        virtual void _rtti_key();
    };
} /* namespace gt2k_game */

class SettingSerialize : public ::Serialize::Base {
public:
    virtual void _rtti_key();
};

class PDIClientRpc {
public:
    virtual void _rtti_key();
};

class IOPLoadModuleBase {
public:
    virtual void _rtti_key();
};

class RaceIOPLoadModules : public ::IOPLoadModuleBase {
public:
    virtual void _rtti_key();
};

class mpegif {
public:
    virtual void _rtti_key();
};

namespace pdistd {
    class PrintFormatTargetBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace pdistd */

class BitStreamBuffer {
public:
    virtual void _rtti_key();
};


class pdi1394 {
public:
    virtual void _rtti_key();
};

#endif /* GT3_CORE_RTTI_TYPES_H */
