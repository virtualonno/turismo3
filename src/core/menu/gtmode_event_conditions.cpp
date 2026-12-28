#define GT3_EMIT_SMART_INDEX_VTABLE
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/smart_index.h"
#include "core/garage/record_data.h"
#include "core/graphics/pgl.h"
#include "core/menu/control_base.h"
#include "core/menu/gtmode_control.h"
#include "core/menu/menu_session.h"
#include "core/menu/mpeg_surface.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_manager_dispatch.h"
#include "core/menu/records_menu_arg.h"
#include "core/menu/records_navigation.h"
#include "core/menu/render_base.h"
#include "core/menu/shortmenu_page.h"
#include "core/system/audio_rpc.h"
#include "core/system/video_mode.h"
#include "core/system/rtti_runtime.h"

struct GameObject;
struct TuningGarage;

extern void setGameObject(GameObject *object);
extern int courseCatalogDemoIdleSeconds(unsigned int catalog);
extern unsigned long long savedGarageSelectedCar(unsigned int status);
extern void updateRiddenCar(TuningGarage *garage, unsigned long long car);
extern int garageNamesMatch(const char *a, const char *b);
extern int endsWithText(const char *suffix, const char *text);
extern void readMenuArgString(char *dst, const char *src);
extern void createAsyncLoadBuffer(int size);
extern void releaseAsyncLoadBuffer();

extern "C" {
void playPageMovie(MpegSurface *surface, const void *spec);
void updateControl(void *ptr);
void unregisterControllers__Q29gt2k_menu11ControlBase(void *control);
extern int smartIndexIntType[2] __asm__("__tiQ29gt2k_menut11SmartIndexT1Zi");
}

namespace gt2k_menu {

extern MpegSurface g_mpegSurface;
extern int g_loggerRenderFlagA;
extern int g_loggerRenderFlagB;

extern PageRecord gtmodePageRecords[];
extern const int gtmodePageRecordCount;
extern PageBinding gtmodePageBindings[];
extern const int gtmodePageBindingCount;
extern PageCallback gtmodePageCallbacks[];
extern const int gtmodePageCallbackCount;
extern PageEvent gtmodePageEvents[];
extern const int gtmodePageEventCount;
extern PageAction gtmodePageActions[];
extern const int gtmodePageActionCount;
extern PageFactory gtmodePageFactories[];
extern const int gtmodePageFactoryCount;

extern int loadControlPage(void *ptr, const void *file);
extern void unloadControlPage(void *ptr);

struct EventRenderClear {
    unsigned char renderHeader[0x3c];
    int clearMode;
    bool clearArg;
    inline void setClear() {
        clearArg = false;
        clearMode = 1;
    }
};

struct TitleMovieSpec {
    const char *path;
    int width;
    int height;
    int fieldMode;
    int waitAudio;
    int repeat;
};

enum SelectStep {
    SelectTitle,
    SelectPage
};

GtmodeControl::GtmodeControl()
    : ControlBase(), m_render(), m_pages(this),
      m_returnToRoot(false), m_entryPage(0), m_enterMap(false),
      m_sortMode(false), m_sortCaption(), m_oilCylinder(0) {
    m_sortCaption.setClamp(WrapIndex);
    m_sortCaption.setRange(0, 6);
    m_sortCaption.setValue(2);
    m_resultB = reinterpret_cast<int>(&m_pages);
}

void GtmodeControl::onUpdate() {
    handlePauseCombo(&m_render);
    ControlBase::onUpdate();
}

void EventMenuFlow::loadResources() {
    loadControlPage(&m_pages, "menu/gt_mode.mbl");
}

void EventMenuFlow::releaseResources() {
    unloadControlPage(&m_pages);
}

void EventMenuFlow::prepare() {
    registerControllers();
    onUpdate();
    g_loggerRenderFlagA = 0;
    reinterpret_cast<EventRenderClear *>(&m_render)->setClear();
    g_loggerRenderFlagB = 0;
    m_pages.reset(m_render.getRoot(), reinterpret_cast<int>(gt2k_game::getGameStatus()) + 0x30d5c);
    m_pages.setRecordsInline(gtmodePageRecords, gtmodePageRecordCount, reinterpret_cast<int>(this));
    m_pages.setCallbacksInline(gtmodePageCallbacks, gtmodePageCallbackCount, this);
    m_pages.setEventsInline(gtmodePageEvents, gtmodePageEventCount, this);
    m_pages.setActionsInline(gtmodePageActions, gtmodePageActionCount, this);
    m_pages.setBindingsInline(gtmodePageBindings, gtmodePageBindingCount, this);
    m_pages.setFactoriesInline(gtmodePageFactories, gtmodePageFactoryCount, this);
    unsigned long long car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    if (car != 0) {
        updateRiddenCar(reinterpret_cast<TuningGarage *>(gt2k_game::getGameStatus()), car);
    }
}

void EventMenuFlow::finish() {
    updateControl(&m_pages);
    setPageMode(2);
    reinterpret_cast<GtmodeRenderOps *>(&m_render)->step();
    unregisterControllers__Q29gt2k_menu11ControlBase(this);
}

static inline RecordsNavigation *flowNavigation(EventMenuFlow *flow) {
    return reinterpret_cast<RecordsNavigation *>(&flow->m_pages);
}

static inline bool flowIsMapEntered(const EventMenuFlow *flow) {
    return flow->m_enterMap != 0;
}

static inline bool flowIsReturningToRoot(const EventMenuFlow *flow) {
    return flow->m_returnToRoot != 0;
}

void EventMenuFlow::runPage(const char *name) {
    flowNavigation(this)->open(name, 0);
    flowNavigation(this)->enter(0);
    setGameObject(reinterpret_cast<GameObject *>(&m_render));
    m_returnToRoot = false;
    while (flowNavigation(this)->done == 0) {
        flowNavigation(this)->update();
        updateScreenSaver(&m_render);
        onUpdate();
    }
    setGameObject(0);
    flowNavigation(this)->finish();
}

int EventMenuFlow::runTitlePage(const char *name, int position) {
    (void)position;
    g_mpegSurface.setPaused(0);
    g_mpegSurface.open(640, VideoHeight);
    int idle = 0;
    TitleMovieSpec spec;
    spec.path = "stream/title_full.pss";
    spec.width = 640;
    spec.height = VideoHeight;
    spec.fieldMode = 1;
    spec.waitAudio = 0;
    spec.repeat = 0;
    playPageMovie(&g_mpegSurface, &spec);
    flowNavigation(this)->open(name, 0);
    flowNavigation(this)->enter(0);
    setGameObject(&m_render);
    m_enterMap = false;
    while (!flowNavigation(this)->isDone()) {
        if (flowNavigation(this)->update()) {
            idle = 0;
        }
        const char *curName = reinterpret_cast<const char *>(this) + 3332;
        if (garageNamesMatch(curName, "root")) {
            idle++;
            if (idle > courseCatalogDemoIdleSeconds(reinterpret_cast<unsigned int>(getCourseDatabase())) * VideoFrameRate) {
                m_pages.setSuspended();
            }
        }
        updateScreenSaver(&m_render);
        onUpdate();
    }
    if (pglGetField() == 4) {
        setPageMode(1);
    }
    m_render.setVisible(0);
    setPageMode(1);
    g_mpegSurface.stopMovie();
    g_mpegSurface.close();
    setGameObject(0);
    m_render.setVisible(1);
    int result = flowNavigation(this)->getResult();
    flowNavigation(this)->finish();
    return result;
}

int EventMenuFlow::selectEvent() {
    char name[64];
    char page[64];
    char entry[64];

    createAsyncLoadBuffer(0xa8000);
    session()->profile.getName(name);
    int step;
    if (garageNamesMatch(name, "root") || garageNamesMatch(name, "replay_theater")) {
        step = SelectTitle;
    } else {
        step = SelectPage;
    }
    int result = 1;
    bool done = false;
    while (!done) {
        switch (step) {
        case SelectTitle:
            if (result == 0) {
                m_entryPage = 1;
            } else {
                int mode = session()->mode;
                if (mode == 1) {
                    m_entryPage = 0;
                } else if (mode == 11) {
                    m_entryPage = 2;
                } else if (mode == 26) {
                    m_entryPage = 3;
                } else if (mode == 25) {
                    m_entryPage = 4;
                } else if (mode == 24) {
                    m_entryPage = 5;
                } else if (mode == 9) {
                    m_entryPage = 6;
                } else {
                    m_entryPage = 0;
                }
            }
            session()->mode = 0;
            result = runTitlePage(name, session()->profile.index);
            if (flowIsMapEntered(this)) {
                strcpy(name, "map");
                step = SelectPage;
            } else {
                reinterpret_cast<PageManagerDispatch *>(&m_pages)->getCurrentPageName(page);
                done = true;
                session()->profile.set(page, -1);
            }
            break;
        case SelectPage:
            runPage(name);
            if (flowIsReturningToRoot(this)) {
                strcpy(name, "root");
                step = SelectTitle;
                result = 0;
            } else {
                reinterpret_cast<PageManagerDispatch *>(&m_pages)->getCurrentPageName(page);
                done = true;
                if (session()->mode == 2 || session()->mode == 3 || session()->mode == 4) {
                    if (endsWithText("_entry", page)) {
                        strcpy(entry, page);
                        readMenuArgString(page, entry);
                    }
                }
                session()->profile.set(page, -1);
            }
            break;
        }
    }
    releaseAsyncLoadBuffer();
    return result;
}

int EventMenuFlow::run() {
    loadResources();
    prepare();
    int result = selectEvent();
    finish();
    releaseResources();
    return result;
}

void EventMenuFlow::runTrade() {
    loadResources();
    prepare();
    createAsyncLoadBuffer(0);
    runPage("hm/hm_gr_trade");
    session()->profile.set("hm/hm", 2);
    releaseAsyncLoadBuffer();
    finish();
    releaseResources();
}

class GtmodeControlAccessors {
    unsigned char controlAndRenderHeader[0x28c];
    unsigned int m_renderContext;
    unsigned int m_renderRoot;
    unsigned char renderRootTail[0x2e4 - 0x294];
    unsigned char m_pageManager[0xdc8 - 0x2e4];
    int m_activeIndex;
    Object *m_pageRoots[2];
    void *m_items[8];
    unsigned char pageHandlersTail[0xe48 - 0xdf4];
    int m_entryPage;
    int m_enterMap;
    int m_powerBefore;
    int m_sortMode;
    SmartIndexT<int> m_smartIndex;
    int m_oilCylinder;

public:
    int getFieldE70() const;
    void setFieldE70(int v);
    void *getSubObjB();
    void *getSubObjA();
    int getFieldE50() const;
    void setFieldE50(int v);
    SmartIndexT<int> *getSmartIndex();
    void setSmartIndexValue(int v);
    int getFieldE54() const;
    void setFieldE54(int v);
    int getFieldE48() const;
    void setFieldE48(int v);
    void *getSubObjC();
    void *getActiveItem() const;
};

struct GtmodeControlFlags {
    unsigned char controlAndPages[0xdc8];
    int activeSlot;
    Object *pageRoots[2];
    int slots[4];
    unsigned char pageTail[0x60];
    int primaryEnabled;
    int mode;
    int secondaryEnabled;

    void enableSecondary();
    void enablePrimary();
};

int GtmodeControlAccessors::getFieldE70() const { return m_oilCylinder; }
void GtmodeControlAccessors::setFieldE70(int v) { m_oilCylinder = v; }
void *GtmodeControlAccessors::getSubObjB() { return &m_renderRoot; }
void *GtmodeControlAccessors::getSubObjA() { return &m_renderContext; }
int GtmodeControlAccessors::getFieldE50() const { return m_powerBefore; }
void GtmodeControlAccessors::setFieldE50(int v) { m_powerBefore = v; }
SmartIndexT<int> *GtmodeControlAccessors::getSmartIndex() { return &m_smartIndex; }
void GtmodeControlAccessors::setSmartIndexValue(int v) { m_smartIndex.setValue(v); }
int GtmodeControlAccessors::getFieldE54() const { return m_sortMode; }
void GtmodeControlAccessors::setFieldE54(int v) { m_sortMode = v; }
int GtmodeControlAccessors::getFieldE48() const { return m_entryPage; }
void GtmodeControlAccessors::setFieldE48(int v) { m_entryPage = v; }
void GtmodeControlFlags::enableSecondary() { secondaryEnabled = 1; }
void GtmodeControlFlags::enablePrimary() { primaryEnabled = 1; }
void *GtmodeControlAccessors::getSubObjC() { return m_pageManager; }
void *GtmodeControlAccessors::getActiveItem() const { return m_items[m_activeIndex]; }

} // namespace gt2k_menu
