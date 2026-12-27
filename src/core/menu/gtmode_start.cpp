#include <new>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/control_base.h"
#include "core/menu/game_status_owner.h"
#include "core/menu/page_manager.h"
#include "core/menu/menu_session.h"
#include "core/menu/render_base.h"
#include "core/system/async_load.h"
#include "core/system/pdistd_heap.h"

namespace gameAudio {
void loadStreamBuffer();
void releaseStreamBuffer();
}
void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();
void shutdownAsyncLoader();

namespace gt2k_menu {

struct RaceRecordCode;
int runRecordDialog(int mode, unsigned long courseKey, unsigned long carKey, RaceRecordCode *code, void *memory, int capacity, int category, int index, void *selection);
void initLoggerRender();

struct EventDisplay {
    GameObject object;
    RootObject root;
};

struct EventMenuFlow {
    ControlBase control;
    EventDisplay render;
    char state[3700 - 656 - sizeof(RootObject)];

    EventMenuFlow() __asm__("__Q29gt2k_menu13GtmodeControl");
    int run();
    void runTrade();
};

int runGtModeMenu() {
    initLoggerRender();
    gameAudio::loadStreamBuffer();
    int result;
    for (;;) {
        void *heap = pdistd::memalign(64, 0x400000);
        allocShortmenuHeap(heap, 0x400000);
        startAsyncLoader();
        {
            EventMenuFlow menu;
            result = menu.run();
            setPageMode(2);
        }
        shutdownAsyncLoader();
        freeShortmenuHeap();
        pdistd::free(heap);
        int mode = session()->mode;
        if (mode == 29) {
            result = runRecordDialog(29, 0, 0, reinterpret_cast<RaceRecordCode *>(
                gt2k_game::getGameStatusOwner()->get()), 0, 0, 0, 0, 0);
            *reinterpret_cast<int *>(gt2k_game::getGameStatusOwner()) = 1;
            if (!result) continue;
            heap = pdistd::memalign(64, 0x400000);
            allocShortmenuHeap(heap, 0x400000);
            startAsyncLoader();
            {
                EventMenuFlow trade;
                trade.runTrade();
                setPageMode(2);
            }
            shutdownAsyncLoader();
            freeShortmenuHeap();
            pdistd::free(heap);
        } else if (mode == 30) {
            heap = pdistd::memalign(64, 0xd00000);
            runRecordDialog(25, 0, 0, 0, heap, 0xd00000, 0, 0, 0);
            session()->profile.set("hm/hm", 4);
            pdistd::free(heap);
        } else break;
    }
    gameAudio::releaseStreamBuffer();
    return result;
}

} // namespace gt2k_menu
