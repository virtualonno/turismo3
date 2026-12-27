#ifndef LOADER_CARD_REQUEST_H
#define LOADER_CARD_REQUEST_H

#include "loader/io.h"
#include <eekernel.h>

extern "C" void waitForMcCompletion(int *command, int *result);
extern "C" int createSemaphore(unsigned int initial);
extern "C" void yieldThread();
extern "C" int signalSemaphore(int semaphore);

namespace pdistd {

extern int cardSemaphore;

// Holds the card semaphore from the start of a libmc call until its command
// has finished. Each card routine is its own source file, as in a library.
template <int Command>
class CardRequest {
    int command;
    int result;
public:
    CardRequest() { WaitSema(cardSemaphore); }
    static void release();
    int wait() {
        waitForMcCompletion(&command, &result);
        release();
        return result;
    }
};

template <int Command>
void CardRequest<Command>::release() {
    signalSemaphore(cardSemaphore);
}

}

#endif
