#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/link_packet_hooks.h"
#include "core/garage/grouped_records.h"
#include "core/garage/record_data.h"
#include "core/menu/arcade_control.h"
#include "core/menu/arcade_item_owners.h"
#include "core/menu/course_movie_path.h"
#include "core/menu/course_page.h"
#include "core/menu/item_state.h"
#include "core/menu/mini_cursor.h"
#include "core/menu/mpeg_image_ops.h"
#include "core/menu/mpeg_surface.h"
#include "core/menu/object.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_movies.h"
#include "core/menu/page_resources.h"
#include "core/menu/player_panels.h"
#include "core/menu/records_menu_arg.h"
#include "core/menu/records_navigation.h"
#include "core/menu/scroll_arrows.h"
#include "core/menu/scroll_loop.h"
#include "core/menu/selection_cursor_host.h"
#include "core/menu/selection_widgets.h"
#include "core/menu/smart_skip_index.h"
#include "core/menu/trial_cross_bar.h"
#include "core/race/race_database.h"
#include "core/race/race_units.h"
#include "core/system/database_io.h"
#include "core/system/pdistd_print_format.h"
#include "gt3/edition.h"
#include <ctype.h>
#include <string.h>

extern pdi1394 *currentPortMap();
extern int raceCategoryType(RaceDatabaseView *db, unsigned long key);
extern void playMenuSe(int soundId);
extern void formatTextBuffer(char *, const char *, ...);
extern unsigned long beginLinkPacket(unsigned, unsigned);
extern "C" int setPageMode(int);
extern "C" void playPageMovie(MpegSurface *, const void *);
namespace ilink { int requestPoll(); }

struct TransitiveObj;

// The course menu reuses a single name buffer across calls.
static char courseVariantNameBuffer[64];

namespace gt2k_menu {

extern MpegSurface g_mpegSurface;

struct ArcadeHeaderOwner;
void showArcadeModeHeader(ArcadeHeaderOwner *);
void hideArcadeModeHeader(ArcadeHeaderOwner *);

typedef void (SelectionCursorHost::*MiniFormatter)(char *, int, int) const;
extern const MiniFormatter courseMiniFormatters[];
MiniCursor *createTrialMiniCursor(SelectionCursorHost *, const char *, SmartIndexT<int> &, MiniFormatter, int);
void jumpScrollTarget(ScrollTarget *, int);
void animateScroll(TransitiveObj *);
void shiftScrollTarget(ScrollTarget *, int);

static inline const GroupedRecords *courses() {
    return reinterpret_cast<const GroupedRecords *>(getCourseDatabase());
}

static inline int distanceDecimals() {
    return raceUnits.distanceUnit ? 3 : 0;
}

int ArcadeControl::isCourseRestrictedForLink(int index) const {
    const char *modeStr = modeName();
    if (!reinterpret_cast<const GroupedRecords *>(getCourseDatabase())->compactEnabled(index, reinterpret_cast<int>(modeStr))) {
        return 1;
    }
    if (mode == 6) {
        RaceDataBase race;
        int need = 0;
        int key = reinterpret_cast<const GroupedRecords *>(getCourseDatabase())->compactKey(index, reinterpret_cast<int>(modeStr));
        switch (raceCategoryType(race.view(), carDatabaseKey(reinterpret_cast<const char *>(key)))) {
        case 0:
            need = 6;
            break;
        case 1:
            need = 4;
            break;
        case 2:
            need = 2;
            break;
        }
        if (currentPortMap()->getGroupSize(1) > need) {
            return 1;
        }
    }
    return 0;
}

// Movie files are lower case on the disc whatever the course record says.
const char *CourseMoviePreview::fullMoviePath(const char *course) const {
    static char path[64] __asm__("path.3") __attribute__((aligned(16)));
    int length = strlen(course);
    strcpy(path, "stream/");
    int end = strlen(path);
    for (int i = 0; i < length; i++)
        path[end++] = tolower(course[i]);
    path[end] = '\0';
    strcat(&path[end], "_full.pss");
    return path;
}

const char *SelectionWidgets::courseVariantName(const char *base) const {
    char *name = courseVariantNameBuffer;
    pdistd::sprintf(name, "%s1", base);
    return name;
}

void ArcadeControl::showCourseMovie() {
    // Japan builds replace the movie preview with a static variant Item instead of an IPIC archive.
#if GT3_DUAL_MPEG_RPC
    g_mpegSurface.stopMovie();
    CourseDatabase *database = getCourseDatabase();
    int selection = course;
    const char *name = reinterpret_cast<const char *>(
        reinterpret_cast<const GroupedRecords *>(database)->compactKey(selection, reinterpret_cast<int>(modeName())));
    IpicArchive archive(movieArchive);
    archive.find(&picture, name);
    reinterpret_cast<MpegImageOps *>(firstButton)->setIpic(&picture);
#else
    CourseDatabase *database = getCourseDatabase();
    int selection = course;
    const char *name = reinterpret_cast<const char *>(
        reinterpret_cast<const GroupedRecords *>(database)->compactKey(selection, reinterpret_cast<int>(modeName())));
    Item *old = picture;
    picture = new Item(reinterpret_cast<SelectionWidgets *>(this)->courseVariantName(name),
                       *reinterpret_cast<const void **>(prefix + 0x4c0));
    *reinterpret_cast<int *>(reinterpret_cast<char *>(firstButton) + 0xcc) =
        *reinterpret_cast<int *>(reinterpret_cast<char *>(picture) + 0xcc);
    delete old;
#endif
}

/* Only Japan shows a page's picture as an item of its own. */
void ArcadeControl::releasePicture() {
#if !GT3_DUAL_MPEG_RPC
    if (picture) {
        delete picture;
        picture = 0;
    }
#endif
}

void PlayerPanels::updateCourseLogo() {
    CourseDatabase *db = getCourseDatabase();
    int sel = courseSel;
    int key = reinterpret_cast<const GroupedRecords *>(db)->compactKey(
        sel,
        reinterpret_cast<int>(reinterpret_cast<const ArcadeControl *>(this)->modeName()));
    char buf[64];
    pdistd::sprintf(buf, "%s_logo", reinterpret_cast<const char *>(key));
    firstTitle = new Item(buf, page.getResources());
    reinterpret_cast<ScrollArrows *>(this)->attach(*reinterpret_cast<ScrollMotion *>(firstTitle), courseLogoTarget);
    reinterpret_cast<Object *>(firstTitle)->attachTo(page.root());
}

void CourseDocOwner::createCourseDoc() {
    Object *parent = page.getRoot();
    CourseDatabase *db = getCourseDatabase();
    int sel = selection;
    int key = reinterpret_cast<const GroupedRecords *>(db)->compactKey(
        sel, reinterpret_cast<int>(reinterpret_cast<const ArcadeControl *>(this)->modeName()));
    char buf[64];
    pdistd::sprintf(buf, "%s_doc", reinterpret_cast<const char *>(key));
    docItem = new Item(buf, page.getResources());
    reinterpret_cast<ScrollArrows *>(this)->attach(*reinterpret_cast<ScrollMotion *>(docItem), target);
    reinterpret_cast<Object *>(docItem)->attachTo(parent);
    arrow = new Item("arrow", page.getResources());
    reinterpret_cast<ScrollArrows *>(this)->attach(*reinterpret_cast<ScrollMotion *>(arrow), target);
    reinterpret_cast<Object *>(arrow)->attachTo(parent);
}

void CoursePage::createDetails() {
    ArcadeControl *arcade = reinterpret_cast<ArcadeControl *>(this);
    ScrollArrows *scroll = reinterpret_cast<ScrollArrows *>(this);
    PageResources *resources = page.getResources();
    Object *parent = page.root();
    lengthLabel = new Item("total_length", resources);
    scroll->attach(*reinterpret_cast<ScrollMotion *>(lengthLabel), reinterpret_cast<ScrollTarget *>(bar));
    lengthLabel->attachTo(parent);
    length = new Item("length", resources);
    {
        char text[64];
        const GroupedRecords *db = courses();
        int metres = db->compactField8(index.rawValue(), reinterpret_cast<int>(arcade->modeName()));
        int distance = raceUnits.convertDistance(metres, 0);
#if !GT3_CONVERTED_UNITS
        for (int i = 0; i < distanceDecimals(); ++i) distance /= 10;
        pdistd::sprintf(text, "%4d%s", distance, raceUnits.shortDistanceLabel());
#else
        switch (distanceDecimals()) {
        case 0:
            pdistd::sprintf(text, "%4d%s", distance, raceUnits.shortDistanceLabel());
            break;
        case 3:
            formatTextBuffer(text, "%.3t%s", distance, raceUnits.shortDistanceLabel());
            break;
        default:
            strcpy(text, "----");
        }
#endif
        length->setText(text);
    }
    scroll->attach(*reinterpret_cast<ScrollMotion *>(length), reinterpret_cast<ScrollTarget *>(bar));
    length->attachTo(parent);
    if (!mode) {
        const GroupedRecords *db = courses();
        int region = db->compactField6(index.rawValue(), reinterpret_cast<int>(arcade->modeName()));
        const char *areas[] = {"area_a", "area_b", "area_c", "area_d", "area_e", "area_f"};
        area = new Item(areas[region], resources);
        scroll->attach(*reinterpret_cast<ScrollMotion *>(area), reinterpret_cast<ScrollTarget *>(bar));
        area->attachTo(parent);
    } else area = 0;
    const char *type = arcade->isCategoryTwo() ? "dirt" : "tarmac";
    surface = new Item(type, resources);
    scroll->attach(*reinterpret_cast<ScrollMotion *>(surface), reinterpret_cast<ScrollTarget *>(bar));
    surface->attachTo(parent);
}

} // namespace gt2k_menu

extern "C" void formatArcadeMiniCourseName(gt2k_menu::ArcadeControl *menu, char *destination, int course_id) {
    const GroupedRecords *database = reinterpret_cast<const GroupedRecords *>(getCourseDatabase());
    int variant = reinterpret_cast<int>(menu->modeName());
    const char *name = reinterpret_cast<const char *>(database->compactKey(course_id, variant));
    pdistd::sprintf(destination, "%s_mini", name);
}

extern "C" void slot_formatArcadeMiniCourseName() __asm__("formatArcadeMiniCourseName");

struct CourseMiniFormatterSlot {
    unsigned int adjust;
    void (*formatter)();
};

extern const CourseMiniFormatterSlot courseMiniFormattersData
    __asm__("_9gt2k_menu$courseMiniFormatters");
const CourseMiniFormatterSlot courseMiniFormattersData __attribute__((aligned(8), section(".sdata"))) = {
    0xffff0000u,
    slot_formatArcadeMiniCourseName,
};
static char kCourseXStorage[8] __asm__("kCourseXStorage.course_page") __attribute__((aligned(8), section(".sdata"))) = "x";
extern const char kCourseXName[] __asm__("kCourseXStorage.course_page");

namespace gt2k_menu {

void CoursePage::createCourse() {
    ArcadeControl *arcade = reinterpret_cast<ArcadeControl *>(this);
    ScrollArrows *scroll = reinterpret_cast<ScrollArrows *>(this);
    PageResources *resources = page.getResources();
    Object *parent = page.root();
    bar = new TrialCrossBar(0);
    reinterpret_cast<ItemState *>(bar)->setResourceByName("cross_bar", resources);
    bar->m_originX = bar->m_posX.getPosition();
    bar->m_originY = bar->m_posY.getPosition();
    bar->attachTo(parent);
    jumpScrollTarget(reinterpret_cast<ScrollTarget *>(bar), index.getValue());
    const GroupedRecords *db = courses();
    const char *name = reinterpret_cast<const char *>(db->compactKey(index.rawValue(), reinterpret_cast<int>(arcade->modeName())));
    map = new Item(name, resources);
    scroll->attach(*reinterpret_cast<ScrollMotion *>(map), reinterpret_cast<ScrollTarget *>(bar));
    map->attachTo(parent);
    reinterpret_cast<PlayerPanels *>(this)->updateCourseLogo();
    reinterpret_cast<CourseDocOwner *>(this)->createCourseDoc();
    createDetails();
    cursor = createTrialMiniCursor(reinterpret_cast<SelectionCursorHost *>(this), "mini_courses", index,
                                   courseMiniFormatters[0], 0);
    reinterpret_cast<ItemSlotOwner *>(cursor)->setItemB(kCourseXName, resources);
    for (int i = 0; i < index.getRange(); ++i) {
        if (arcade->isCourseRestrictedForLink(i)) cursor->setSlotValue(i, 1);
    }
    cursor->attachTo(parent);
    reinterpret_cast<TimeTrialDocOwner *>(this)->createArrowPair(reinterpret_cast<ScrollRange &>(index), resources, parent);
    arcade->showCourseMovie();
}

void CoursePage::refreshCourse() {
    SmartCourseIndex *selection = &index;
    ArcadeControl *arcade = reinterpret_cast<ArcadeControl *>(this);
    ScrollArrows *scroll = reinterpret_cast<ScrollArrows *>(this);
    PageResources *resources = page.getResources();
    Object *parent = page.root();
    arcade->showCourseMovie();
    shiftScrollTarget(reinterpret_cast<ScrollTarget *>(bar), selection->SmartSkipIndex::getValue());
    animateScroll(reinterpret_cast<TransitiveObj *>(map));
    const GroupedRecords *db = courses();
    const char *name = reinterpret_cast<const char *>(db->compactKey(index.rawValue(), reinterpret_cast<int>(arcade->modeName())));
    map = new Item(name, resources);
    scroll->attach(*reinterpret_cast<ScrollMotion *>(map), reinterpret_cast<ScrollTarget *>(bar));
    map->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(logo));
    reinterpret_cast<PlayerPanels *>(this)->updateCourseLogo();
    animateScroll(reinterpret_cast<TransitiveObj *>(doc));
    animateScroll(reinterpret_cast<TransitiveObj *>(arrow));
    reinterpret_cast<CourseDocOwner *>(this)->createCourseDoc();
    animateScroll(reinterpret_cast<TransitiveObj *>(lengthLabel));
    animateScroll(reinterpret_cast<TransitiveObj *>(length));
    if (area) animateScroll(reinterpret_cast<TransitiveObj *>(area));
    animateScroll(reinterpret_cast<TransitiveObj *>(surface));
    createDetails();
    scroll->update(reinterpret_cast<ScrollRange &>(*selection));
}

void SelectionWidgets::clearCourses() {
    courseDetails[2] = 0;
    courseDetails[4] = 0;
    courseDetails[5] = 0;
    courseDetails[6] = 0;
    controls[0] = 0;
    controls[2] = 0;
    clear();
    courseDetails[1] = 0;
    courseDetails[0] = 0;
    controls[1] = 0;
    courseDetails[3] = 0;
}

int ArcadeControl::selectCourse(int result) {
    RecordsNavigation *page = reinterpret_cast<RecordsNavigation *>(prefix + 0x2e4);
    SelectionInput *input = reinterpret_cast<SelectionInput *>(this);
    ScrollLoopControl *scroll = reinterpret_cast<ScrollLoopControl *>(this);
    CoursePage *coursePage = reinterpret_cast<CoursePage *>(this);
    CourseMoviePreview *preview = reinterpret_cast<CourseMoviePreview *>(this);
    ArcadeHeaderOwner *header = reinterpret_cast<ArcadeHeaderOwner *>(this);
    playPageMovie(&g_mpegSurface, &modeMovie[CoursePageMovie]);
    int linked = mode == 6;
    pdi1394 *port = currentPortMap();
    page->open("ar/select_course", 0);
    page->enter(0);
    if (result) {
        SmartIndexT<int> *index = reinterpret_cast<SmartIndexT<int> *>(&course);
        const GroupedRecords *database = courses();
        index->setRange(0, database->compactCount(reinterpret_cast<int>(modeName())));
        index->setValue(0);
        index->setClamp(ClampIndex);
        if (lastChoices()->mode == mode) index->setValue(lastChoices()->course);
    }
    coursePage->createCourse();
    int delay = OpenMovieDelay;
    scroll->animateScrollTarget();
    const GroupedRecords *database = courses();
    int selection = course;
    const char *movie = preview->fullMoviePath(reinterpret_cast<const char *>(
        database->compactKey(selection, reinterpret_cast<int>(modeName()))));
    g_mpegSurface.setPaused(1);
    if (result && !mode) showArcadeModeHeader(header);
    setPageMode(10);
    if (linked && !port->setDestination(1)) {
        result = 0;
        goto close;
    }
    while (1) {
        if (input->keys()->left || input->keys()->right) {
            int moved = 0;
            if (input->keys()->left) moved = stepIndex(&course, -1);
            else if (input->keys()->right) moved = stepIndex(&course, 1);
            if (moved) {
                playMenuSe(10);
                coursePage->refreshCourse();
                const GroupedRecords *database = courses();
                int selection = course;
                movie = preview->fullMoviePath(reinterpret_cast<const char *>(
                    database->compactKey(selection, reinterpret_cast<int>(modeName()))));
                g_mpegSurface.setPaused(1);
                delay = ChangeMovieDelay;
            } else playMenuSe(4);
        } else if (input->keys()->confirm || input->keys()->cancel) {
            if (input->keys()->confirm && isCourseRestrictedForLink(course)) {
                playMenuSe(4);
                input->onUpdate();
                continue;
            }
            if (input->keys()->confirm) {
                if (linked) {
                    beginLinkPacket(reinterpret_cast<unsigned>(port), 16);
                    port->putByte(course);
                    finishLinkPacket(port);
                    port->transmit(1);
                    port->sendZero();
                } else {
                    playMenuSe(5);
                    result = 1;
                    break;
                }
            } else if (input->keys()->cancel) {
                if (linked) ilink::requestPoll();
                else {
                    playMenuSe(1);
                    result = 0;
                    break;
                }
            }
        } else if (linked && port->receive()) break;
        if (delay > 0 && --delay <= 0 && movie) {
            DatabaseFileInfo info;
            if (findDatabaseFile(movie, &info, &databaseIoContext) >= 0) {
                while (g_mpegSurface.play(movie, 0, 0)) input->onUpdate();
                movie = 0;
                g_mpegSurface.setPaused(0);
            }
        }
        input->onUpdate();
        if (input->expired()) break;
        else continue;
    }
    if (linked) {
        result = port->receiveGroup(1, 2);
        if (result) {
            port->selectInput(-1);
            reinterpret_cast<SmartIndexT<int> *>(&course)->setValue(port->getByte());
            finishLinkInput(port);
            playMenuSe(5);
        } else playMenuSe(1);
    }
close:
    if (!result && !mode) hideArcadeModeHeader(header);
    scroll->runScrollLoop();
    g_mpegSurface.setPaused(0);
    reinterpret_cast<SelectionWidgets *>(this)->clearCourses();
    releasePicture();
    input->onUpdate();
    lastChoices()->course = course;
    page->finish();
    setPageMode(2);
    return result;
}

} // namespace gt2k_menu
