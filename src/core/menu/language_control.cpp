#include "gt3/edition.h"

#if GT3_MULTI_LANGUAGE_BOOT
#include <new>
#include "core/menu/control_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/page_manager.h"
#include "core/menu/records_navigation.h"
#include "core/menu/render_base.h"
#endif

#if GT3_MULTI_LANGUAGE_BOOT
int garageNamesMatch(const char *a, const char *b);
void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();

namespace pdistd {
void *memalign(unsigned alignment, unsigned size);
void free(void *memory);
}

extern "C" void updateControl(void *pages);

namespace gt2k_menu {

int loadControlPage(void *pages, const void *path);
void unloadControlPage(void *pages);
void initLoggerRender();
void applyLanguageSelection(int language);
extern int g_loggerRenderFlagA;
extern int g_loggerRenderFlagB;

struct LanguageEvent {
    const char *name;
    void (*handler)(void *control, const char *argument);

    LanguageEvent(const char *event, void (*function)(void *, const char *))
        : name(event), handler(function) {}
};

void setLanguageByName(void *, const char *name) {
    int language = 2;
    do {
        if (garageNamesMatch(name, "br")) {
            language = 2;
            break;
        }
        if (garageNamesMatch(name, "fr")) {
            language = 3;
            break;
        }
        if (garageNamesMatch(name, "gr")) {
            language = 4;
            break;
        }
        if (garageNamesMatch(name, "it")) {
            language = 5;
            break;
        }
        if (garageNamesMatch(name, "sp")) {
            language = 6;
            break;
        }
    } while (0);
    applyLanguageSelection(language);
}

static LanguageEvent s_languageEvents[1] = {
    LanguageEvent("set_lang", setLanguageByName),
};

enum { LanguageHeapBytes = 0x100000 };

class LangControl : public ControlBase {
    RenderBase m_render;
    PageManager m_pages;

public:
    LangControl() : m_pages(this) {
        RecordsNavigation *navigation = reinterpret_cast<RecordsNavigation *>(&m_pages);
        loadControlPage(&m_pages, "menu/language.mbl");
        m_pages.reset(m_render.getRoot(), 0);
        m_pages.setEventsInline(reinterpret_cast<PageEvent *>(s_languageEvents), 1, this);
        initLoggerRender();
        g_loggerRenderFlagA = 0;
        g_loggerRenderFlagB = 0;
        void *heap = pdistd::memalign(64, LanguageHeapBytes);
        allocShortmenuHeap(heap, LanguageHeapBytes);
        registerControllers();
        setPageMode(2);
        navigation->open("root", 0);
        navigation->enter(0);
        m_render.initRoot();
        m_render.setClearMode(1, 0);
        do {
            if (m_pages.isDone())
                break;
            do {
            navigation->update();
            ControlBase::onUpdate();
            } while (!m_pages.isDone());
        } while (0);
        m_render.termRoot();
        updateControl(&m_pages);
        setPageMode(2);
        freeShortmenuHeap();
        pdistd::free(heap);
        unregisterControllers();
        unloadControlPage(&m_pages);
    }
};

void runLanguageMenu() {
    LangControl control;
}

} // namespace gt2k_menu
#endif
