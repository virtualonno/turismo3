#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/link_packet_hooks.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/garage/grouped_records.h"
#include "core/garage/record_data.h"
#include "core/menu/arcade_control.h"
#include "core/menu/arcade_item_owners.h"
#include "core/menu/course_movie_path.h"
#include "core/menu/course_page.h"
#include "core/menu/game_status_owner.h"
#include "core/menu/item_state.h"
#include "core/menu/mini_cursor.h"
#include "core/menu/mpeg_image_ops.h"
#include "core/menu/mpeg_surface.h"
#include "core/menu/object.h"
#include "core/menu/page_movies.h"
#include "core/menu/page_resources.h"
#include "core/menu/records_menu_arg.h"
#include "core/menu/records_navigation.h"
#include "core/menu/scroll_arrows.h"
#include "core/menu/scroll_loop.h"
#include "core/menu/selection_cursor_host.h"
#include "core/menu/selection_widgets.h"
#include "core/menu/trial_cross_bar.h"
#include "core/system/database_io.h"
#include "core/system/pdistd_print_format.h"
#include "gt3/edition.h"
#include <string.h>

int savedGarageCarCount(unsigned int garage);
pdi1394 *currentPortMap();
void playMenuSe(int soundId);
extern "C" int setPageMode(int);
extern "C" void playPageMovie(MpegSurface *, const void *);
extern unsigned long beginLinkPacket(unsigned, unsigned);

struct TransitiveObj;

namespace gt2k_menu {

extern MpegSurface g_mpegSurface;

struct ArcadeHeaderOwner;
void showArcadeTrackHeader(ArcadeHeaderOwner *);
void hideArcadeTrackHeader(ArcadeHeaderOwner *);
void animateScroll(TransitiveObj *);
void shiftScrollTarget(ScrollTarget *, int);
void jumpScrollTarget(ScrollTarget *, int);

typedef void (ArcadeControl::*ClassFormatter)(char *, int) const;
extern const ClassFormatter classMiniFormatters[];

struct ArcadeDisabledItemOwner {
    unsigned char pad000[0x4c0];
    const void *arg;

    Item *createDisabledItem(int disabled, int player);
    Item *createClassLogoItem(int player);
};

Item *ArcadeDisabledItemOwner::createDisabledItem(int disabled, int player) {
    const void *a = arg;
    const char *name;
    if (disabled) {
        name = (player != 2) ? "disabled" : "disabled_2p";
    } else {
        name = "undisabled";
    }
    return new Item(name, a);
}

int ArcadeControl::classRestricted(int selection, int player) {
    switch (selection) {
    case 0: case 1: case 2: case 3:
        return isCategoryTwo();
    case 4:
        return isCategoryTwo() ^ 1;
    case 5: case 6:
        return carCount(player) <= 0;
    case 7: case 8:
        break;
    }
    return 0;
}

void ArcadeControl::showClassMovie() {
    // Japan builds replace the movie preview with a static variant Item instead of an IPIC archive.
#if GT3_DUAL_MPEG_RPC
    g_mpegSurface.stopMovie();
    const char *name = classResource(firstClass);
    IpicArchive archive(movieArchive);
    archive.find(&picture, name);
    reinterpret_cast<MpegImageOps *>(secondButton)->setIpic(&picture);
#else
    const char *name = classResource(firstClass);
    Item *old = picture;
    picture = new Item(reinterpret_cast<SelectionWidgets *>(this)->courseVariantName(name),
                       *reinterpret_cast<const void **>(prefix + 0x4c0));
    *reinterpret_cast<int *>(reinterpret_cast<char *>(secondButton) + 0xcc) =
        *reinterpret_cast<int *>(reinterpret_cast<char *>(picture) + 0xcc);
    delete old;
#endif
}

Item *ArcadeDisabledItemOwner::createClassLogoItem(int player) {
    unsigned char *base = reinterpret_cast<unsigned char *>(this);
    int *sel = (player != 2)
        ? reinterpret_cast<int *>(base + 0x38dc)
        : reinterpret_cast<int *>(base + 0x3974);
    const void *a = arg;
    const char *res = reinterpret_cast<const ArcadeControl *>(this)->classResource(*sel);
    char buf[64];
    pdistd::sprintf(buf, "%s_logo", res);
    return new Item(buf, a);
}

static char kClassDocFmtStorage[8] __asm__("kClassDocFmtStorage.class_mini") __attribute__((aligned(8), section(".sdata"))) = "%s_doc";
extern const char kClassDocFmt[] __asm__("kClassDocFmtStorage.class_mini");

Item *ClassPage::createDoc(int player) {
    ArcadeControl *arcade = reinterpret_cast<ArcadeControl *>(this);
    SmartIndexT<int> &index = player != 2 ? first : second;
    const void *resources = page.getResources();
    char name[64];
    if (!arcade->classRestricted(index.rawValue(), 0)) {
        const char *resource = arcade->classResource(index.rawValue());
        pdistd::sprintf(name, kClassDocFmt, resource);
    } else {
        switch (index.rawValue()) {
        case 0: case 1: case 2: case 3:
            strcpy(name, "disable_road_doc");
            break;
        case 4:
            strcpy(name, "disable_dirt_doc");
            break;
        case 5: case 6:
            strcpy(name, "disable_no_car_doc");
            break;
        }
    }
    return new Item(name, resources);
}

void ArcadeControl::formatClassMini(char *name, int selection) const {
    const char *resource = classResource(selection);
    pdistd::sprintf(name, "%s_mini", resource);
}

const ClassFormatter classMiniFormatters[] = { &ArcadeControl::formatClassMini };

void ClassPage::createClass() {
    ArcadeControl *arcade = reinterpret_cast<ArcadeControl *>(this);
    ScrollArrows *scroll = reinterpret_cast<ScrollArrows *>(this);
    ArcadeDisabledItemOwner *items = reinterpret_cast<ArcadeDisabledItemOwner *>(this);
    PageResources *resources = page.getResources();
    Object *parent = page.root();
    bar = new TrialCrossBar(0);
    reinterpret_cast<ItemState *>(bar)->setResourceByName("cross_bar", resources);
    bar->m_originX = bar->m_posX.getPosition();
    bar->m_originY = bar->m_posY.getPosition();
    jumpScrollTarget(reinterpret_cast<ScrollTarget *>(bar), first.rawValue());
    bar->attachTo(parent);
    cursor = createTrialMiniCursor(reinterpret_cast<SelectionCursorHost *>(this), "mini_classes", first,
                                   reinterpret_cast<const MiniFormatter &>(classMiniFormatters[0]), 0);
    reinterpret_cast<ItemSlotOwner *>(cursor)->setItemB("x", resources);
    if (arcade->isCategoryTwo()) {
        cursor->setSlotValue(0, 1);
        cursor->setSlotValue(1, 1);
        cursor->setSlotValue(2, 1);
        cursor->setSlotValue(3, 1);
    } else cursor->setSlotValue(4, 1);
    if (savedGarageCarCount(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus())) <= 0)
        cursor->setSlotValue(5, 1);
    if (savedGarageCarCount(reinterpret_cast<unsigned int>(gt2k_game::getGameStatusOwner()->get())) <= 0)
        cursor->setSlotValue(6, 1);
    cursor->attachTo(parent);
    reinterpret_cast<TimeTrialDocOwner *>(this)->createArrowPair(reinterpret_cast<ScrollRange &>(first), resources, parent);
    logo = items->createClassLogoItem(0);
    scroll->attach(*reinterpret_cast<ScrollMotion *>(logo), reinterpret_cast<ScrollTarget *>(bar));
    logo->attachTo(parent);
    arrow = new Item("arrow", resources);
    scroll->attach(*reinterpret_cast<ScrollMotion *>(arrow), reinterpret_cast<ScrollTarget *>(bar));
    arrow->attachTo(parent);
    doc = createDoc(0);
    scroll->attach(*reinterpret_cast<ScrollMotion *>(doc), reinterpret_cast<ScrollTarget *>(bar));
    doc->attachTo(parent);
    disabled = items->createDisabledItem(arcade->classRestricted(first.rawValue(), 0), 0);
    scroll->attach(*reinterpret_cast<ScrollMotion *>(disabled), reinterpret_cast<ScrollTarget *>(bar));
    disabled->attachTo(parent);
    arcade->showClassMovie();
}

void ClassPage::refreshClass() {
    ArcadeControl *arcade = reinterpret_cast<ArcadeControl *>(this);
    ScrollArrows *scroll = reinterpret_cast<ScrollArrows *>(this);
    ArcadeDisabledItemOwner *items = reinterpret_cast<ArcadeDisabledItemOwner *>(this);
    SmartIndexT<int> *index = &first;
    Object *parent = page.root();
    arcade->showClassMovie();
    shiftScrollTarget(reinterpret_cast<ScrollTarget *>(bar), index->rawValue());
    scroll->update(reinterpret_cast<ScrollRange &>(*index));
    animateScroll(reinterpret_cast<TransitiveObj *>(logo));
    logo = items->createClassLogoItem(0);
    scroll->attach(*reinterpret_cast<ScrollMotion *>(logo), reinterpret_cast<ScrollTarget *>(bar));
    logo->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(arrow));
    arrow = new Item("arrow", page.getResources());
    scroll->attach(*reinterpret_cast<ScrollMotion *>(arrow), reinterpret_cast<ScrollTarget *>(bar));
    arrow->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(doc));
    doc = createDoc(0);
    scroll->attach(*reinterpret_cast<ScrollMotion *>(doc), reinterpret_cast<ScrollTarget *>(bar));
    doc->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(disabled));
    disabled = items->createDisabledItem(arcade->classRestricted(first.rawValue(), 0), 0);
    scroll->attach(*reinterpret_cast<ScrollMotion *>(disabled), reinterpret_cast<ScrollTarget *>(bar));
    disabled->attachTo(parent);
}

void SelectionWidgets::clearClasses() {
    classLabels[0] = 0;
    classLabels[1] = 0;
    clear();
    controls[0] = 0;
    controls[1] = 0;
    controls[2] = 0;
    listPanel = 0;
}

int ArcadeControl::selectClass(int result) {
    RecordsNavigation *page = reinterpret_cast<RecordsNavigation *>(prefix + 0x2e4);
    SelectionInput *input = reinterpret_cast<SelectionInput *>(this);
    ScrollLoopControl *scroll = reinterpret_cast<ScrollLoopControl *>(this);
    ClassPage *classes = reinterpret_cast<ClassPage *>(this);
    CourseMoviePreview *preview = reinterpret_cast<CourseMoviePreview *>(this);
    ArcadeHeaderOwner *header = reinterpret_cast<ArcadeHeaderOwner *>(this);
    SmartIndexT<int> *index = reinterpret_cast<SmartIndexT<int> *>(&firstClass);
    int linked = mode == 6;
    pdi1394 *port = currentPortMap();
    playPageMovie(&g_mpegSurface, &modeMovie[ClassPageMovie]);
    page->open("ar/select_class", 0);
    page->enter(0);
    index->setValue(lastChoices()->carClass);
    if (isCategoryTwo()) {
        if (firstClass < 4) index->setValue(4);
    } else if (firstClass == 4) index->setValue(0);
    classes->createClass();
    int delay = OpenMovieDelay;
    const char *movie = preview->fullMoviePath(classResource(firstClass));
    g_mpegSurface.setPaused(1);
    if (linked && !port->setDestination(1)) {
        result = 0;
        goto close;
    }
    scroll->animateScrollTarget();
    if (result && !mode) showArcadeTrackHeader(header);
    setPageMode(10);
    for (;;) {
        if (input->keys()->left || input->keys()->right) {
            int moved = 0;
            if (input->keys()->left) moved = stepIndex(&firstClass, -1);
            else if (input->keys()->right) moved = stepIndex(&firstClass, 1);
            if (moved) {
                playMenuSe(10);
                classes->refreshClass();
                movie = preview->fullMoviePath(classResource(firstClass));
                g_mpegSurface.setPaused(1);
                delay = ChangeMovieDelay;
            } else playMenuSe(4);
        } else if (input->keys()->confirm || input->keys()->cancel) {
            if (input->keys()->confirm && classRestricted(firstClass, 0)) {
                playMenuSe(4);
            } else if (input->keys()->confirm) {
                if (linked) {
                    beginLinkPacket(reinterpret_cast<unsigned>(port), 16);
                    port->putByte(firstClass);
                    finishLinkPacket(port);
                    port->transmit(1);
                    port->sendZero();
                } else {
                    playMenuSe(5);
                    result = 1;
                    goto chosen;
                }
            } else if (input->keys()->cancel) {
                if (linked) port->sendZero();
                else {
                    playMenuSe(1);
                    result = 0;
                    goto chosen;
                }
            }
        } else if (linked && port->receive()) goto chosen;
        if (delay > 0 && --delay <= 0 && movie) {
            DatabaseFileInfo info;
            if (findDatabaseFile(movie, &info, &databaseIoContext) >= 0) {
                while (g_mpegSurface.play(movie, 0, 0)) input->onUpdate();
                movie = 0;
                g_mpegSurface.setPaused(0);
            }
        }
        input->onUpdate();
        if (input->expired()) {
            result = 0;
            goto close;
        }
    }
chosen:
    if (linked) {
        result = port->receiveGroup(1, 2);
        if (result) {
            port->selectInput(-1);
            int choice = port->getByte();
            finishLinkInput(port);
            index->setValue(choice);
        }
    }
close:
    if (!result && !mode) hideArcadeTrackHeader(header);
    scroll->runScrollLoop();
    g_mpegSurface.setPaused(0);
    reinterpret_cast<SelectionWidgets *>(this)->clearClasses();
    releasePicture();
    // The remembered car belongs to the class it was chosen from.
    if (lastChoices()->carClass != firstClass) lastChoices()->car = 0;
    lastChoices()->carClass = firstClass;
    page->finish();
    setPageMode(2);
    return result;
}

} // namespace gt2k_menu
