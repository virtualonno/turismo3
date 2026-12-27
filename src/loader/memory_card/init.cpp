#include "loader/card_request.h"

namespace pdistd {

int cardSemaphore = -1;

void initMemoryCards() {
    if (cardSemaphore < 0) {
        cardSemaphore = createSemaphore(1);
        WaitSema(cardSemaphore);
        while (sceMcInit())
            yieldThread();
        CardRequest<0>::release();
    }
}

}
