#ifndef GT3_CORE_MENU_ARCADE_CONTROL_H
#define GT3_CORE_MENU_ARCADE_CONTROL_H

#include "gt3/edition.h"

#include "core/menu/ipic.h"

namespace gt2k_menu {

class Item;
struct ArcadeSelection;

class ArcadeControl;

Item *createButton(ArcadeControl *page, const void *arg, int index, const void *data);
void createFirstButton(ArcadeControl *page, const void *arg, int index, const void *data);
void createSecondButton(ArcadeControl *page, const void *arg, int index, const void *data);
int topEntry(const ArcadeControl *page);
int connectEntry(const ArcadeControl *page);

class ArcadeControl {
    friend struct ArcadeLabels;
    friend struct CoursePage;
    friend struct ClassPage;
    friend void createFirstButton(ArcadeControl *page, const void *arg, int index, const void *data);
    friend void createSecondButton(ArcadeControl *page, const void *arg, int index, const void *data);
    friend int topEntry(const ArcadeControl *page);
    char prefix[0xdc8];
    int activeSlot;
    void *panels[2];
    unsigned int slotValues[2];
    char setup[0x6c];
    ArcadeSelection *selection;
    int setupState;
    char firstPreview[0x1538];
    char secondPreview[0x1538];
    int course;
    char courseState[0x18];
    int firstClass;
    char firstOptions[0x14];
    int firstCar;
    char firstCarState[0x1c];
    int firstColor;
    char firstState[0x5c];
    int secondClass;
    char secondOptions[0x14];
    int secondCar;
    char secondCarState[0x1c];
    int secondColor;
#if !GT3_DUAL_MPEG_RPC
    char secondState[0x5c];
#else
    char secondState[0x5c];
    const void *movieArchive;
    Ipic picture;
#endif
    int mode;
    int selectionMode;
#if !GT3_DUAL_MPEG_RPC
    char menuState[28];
    Item *picture;
    char pictureLayout[80];
#else
    char menuState[0x70];
#endif
    Item *firstButton;
    char buttonLayout[0x1c];
    Item *secondButton;
    char previewLayout[0x14];
    void *firstBody;
    char bodyLayout[0x68];
    void *secondBody;
    char previewState[0x8c];
    int previewOnly;

    void loadResources();
    void showCourseMovie();
    void showClassMovie();
    void releaseResources();
    void releasePicture();
    void prepareMenu();
    int runSelection();
    int pushStart(int);
    void finishSelection(int result);
    int prepareEntry();
    int connect(int);
    int waitForPeers(int);
    int waitForRace(int);
    int runLink(int);
    enum Step { Level = 2, Link = 4, Cars, Course, Class, Trial, Wait = 10 };
    int selectMode(int);
    int selectLevel(int);
    int showGoodies(int);
    int selectCourse(int);
    int selectClass(int);
    int selectCar(int);
    int selectTwoCars(int);
    int selectTrial(int);
    int runSingleRace();
    int runCompulsory();
    int runTimeAttack();
    int runTwoPlayer();

    void configureColors(void *preview, int selection, int *color);

public:
    int run();
    int runEntry();
    int runAttract();
    int runPreview();
    int classRestricted(int selection, int player);
    int isCategoryTwo() const;
    int isCourseRestrictedForLink(int index) const;
    int carRestricted(int index, int player);
    int carCount(int player);
    void *garageCar(int player);
    void applyBodyColor(int player);
    void configurePlayerColors(int player);
    bool usesStandardClass(int player) const;
    int modeButton() const;
    const char *modeName() const;
    const char *raceCode();
    static const char *className(int selection);
    const char *classResource(int selection) const;
    const char *playerClassName(int player) const;
    const char *playerClassResource(int player) const;
    void formatClassMini(char *name, int selection) const;
    unsigned int activeSlotValue() const;
};

} // namespace gt2k_menu

#endif
