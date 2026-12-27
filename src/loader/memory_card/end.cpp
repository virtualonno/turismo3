#include "loader/card_request.h"

namespace pdistd {

void endMemoryCards() {
    if (cardSemaphore >= 0) {
        DeleteSema(cardSemaphore);
        cardSemaphore = -1;
    }
}

}
