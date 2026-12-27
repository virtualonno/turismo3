#include <new>
#include "core/menu/arcade_args.h"
#include "core/menu/arcade_control.h"
#include "core/menu/arcade_destination.h"
#include "core/menu/ending_movie.h"
#include "core/menu/game_status_owner.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/smart_index_double_range.h"
#include "core/garage/game_status_view.h"
#include "core/system/async_load.h"
#include "core/system/pdistd_heap.h"
#include "core/system/video_mode.h"
#include "gt3/edition.h"

extern "C" int setPageMode(int);
void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();
void shutdownAsyncLoader();

namespace gt2k_menu {

struct RaceRecordCode;
void initLoggerRender();
int runArcadeMenu(ArcadeControl *control);
int runRecordDialog(int mode, unsigned long courseKey, unsigned long carKey, RaceRecordCode *code, void *memory, int capacity, int category, int index, void *selection);

struct IpicControl {
#if !GT3_DUAL_MPEG_RPC
    unsigned char storage[0x3bc0];
#else
    unsigned char storage[0x3be0];
#endif
    explicit IpicControl(ArcadeArgs *);
    ~IpicControl();
    ArcadeControl *arcade() { return reinterpret_cast<ArcadeControl *>(this); }
};

int runArcadeSession(ArcadeArgs *args) {
#if !GT3_DUAL_MPEG_RPC
    const int size = 0x300000;
#else
    const int size = 0x380000;
#endif
    initLoggerRender();
    void *heap = pdistd::memalign(64, size);
#if GT3_SHARED_MPEG_BUFFERS
    allocShortmenuHeap(heap, size - 16);
#else
    allocShortmenuHeap(heap, size);
#endif
    startAsyncLoader();
    setPageMode(2);
    int result;
    {
        IpicControl control(args);
        result = runArcadeMenu(control.arcade());
        setPageMode(1);
    }
    shutdownAsyncLoader();
    freeShortmenuHeap();
    pdistd::free(heap);
    return result;
}

int runArcadeSessions(ArcadeArgs *args) {
    int result;
    for (;;) {
        result = runArcadeSession(args);
        setPageMode(2);
        if (destination()->page == 28) {
            runRecordDialog(28, 0, 0, reinterpret_cast<RaceRecordCode *>(
                gt2k_game::getGameStatusOwner()->get()), 0, 0, 0, 0, 0);
            *reinterpret_cast<int *>(gt2k_game::getGameStatusOwner()) = 1;
            setPageMode(2);
        } else if (destination()->page == 14) {
            EndingMovie movie("stream/ending_short_full.pss");
            playMenuMovie(&movie);
            setPageMode(2);
        } else if (destination()->page == 15) {
            EndingMovie movie("stream/ending_long_full.pss");
            playMenuMovie(&movie);
            setPageMode(2);
        } else break;
    }
    return result;
}

int runArcadePreview() {
    initLoggerRender();
    const int size = 0x400000;
    unsigned char *heap = static_cast<unsigned char *>(pdistd::memalign(64, size));
    for (int i = 0; i < size; ++i)
        heap[i] = 0xa5;
    allocShortmenuHeap(heap, size);
    startAsyncLoader();
    setPageMode(2);
    int result;
    {
        ArcadeArgs args;
        IpicControl control(&args);
        result = control.arcade()->runPreview();
        setPageMode(1);
    }
    shutdownAsyncLoader();
    int overwritten = 0;
    for (int i = size - 16; i < size; ++i)
        if (heap[i] != 0xa5)
            ++overwritten;
    freeShortmenuHeap();
    pdistd::free(heap);
    return result;
}

} // namespace gt2k_menu
