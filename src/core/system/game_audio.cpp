#include "core/system/audio_rpc.h"

namespace gameAudio {
    void initializeMusic();
    void loadInstruments();
    void releaseInstruments();
    void shutdownMusic();

    void initialize() {
        pdispu2::sendCmd(1, 1, 1);
        initializeMusic();
        loadInstruments();
    }

    void shutdown() {
        releaseInstruments();
        shutdownMusic();
    }
}
