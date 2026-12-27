#include "ee_hw.h"
#include "loader/io.h"
#include "loader/print.h"
#include <eekernel.h>

static int fileSemaphore = -1;

int lockFileIO() {
    int id = fileSemaphore;
    if (id == -1) {
        id = createSemaphore(1);
        fileSemaphore = id;
    }
    return WaitSema(id);
}

void unlockFileIO() {
    signalSemaphore(fileSemaphore);
}

extern "C" {

/* Stop in an attached debugger. Execution can continue past the trap, so both
   entries report success; abort() uses the second in place of raise(). */
int loaderBreakpoint1() {
    ee_break0();
    return 0;
}

int loaderBreakpoint2() {
    ee_break0();
    return 0;
}

}

namespace pdistd {

void printString(const char *text) {
    scePrintf("%s", text);
}

}
