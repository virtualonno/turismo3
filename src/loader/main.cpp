#include "loader/image.h"
#include "loader/core.h"
#include "loader/display.h"
#include "loader/filename.h"
#include "loader/io.h"
#include <libcdvd.h>
#include <libgraph.h>
#include <string.h>

namespace Boot {

struct ImageChoice {
    unsigned short version;
    const char *name;
    ImageLoader::Source *source;

    ImageChoice();
    ~ImageChoice();
    ImageLoader::Source *take();

    bool load() {
        if (source)
            return source->load(name);
        return false;
    }

    void clear() {
        if (source)
            source->clear();
    }
};

ImageChoice::~ImageChoice() {
    delete source;
}

ImageChoice::ImageChoice() : version(0), name(0), source(0) {}

ImageLoader::Source *ImageChoice::take() {
    ImageLoader::Source *result = source;
    source = 0;
    return result;
}

const char *hostImage = "core.gt3";
const char *discImage = "core.gt3";
const char *cardImage = "core.gt3";
const char *sourceNames[] = { "DISK", "MCARD 0", "MCARD 1", "HOST" };

ImageLoader::Source *selectImage() {
    using namespace ImageLoader;
    ImageChoice images[4];
    images[3].name = hostImage;
    images[2].name = images[1].name = cardImage;
    images[0].name = discImage;
    sceCdDiskReady(0);

    typedef MCardSource_<0, 0> Card0;
    typedef MCardSource_<1, 0> Card1;

#define CHECK_IMAGE(image, type, versionType, query) \
    do { \
        ImageChoice &choice = image; \
        versionType version = query; \
        if (version) { \
            found = true; \
            choice.version = version; \
            if (!choice.source) \
                choice.source = new type; \
        } \
    } while (0)

    for (;;) {
        bool found = false;
        do {
            if (!startHeld) {
                ImageChoice &firstCard = images[1];
                CHECK_IMAGE(firstCard, Card0, unsigned short, MCardSource::version(firstCard.name, 0, 0));
                CHECK_IMAGE(images[2], Card1, unsigned short, MCardSource::version(images[2].name, 1, 0));
            }
            CHECK_IMAGE(images[0], DiskSource, unsigned int, DiskSource::version(images[0].name));
        } while (!found);
#undef CHECK_IMAGE

        // Later sources win ties, so a card can override the disc at the same version.
        unsigned int best = 0;
        for (unsigned int i = 1; i < 4; ++i) {
            if (images[i].version >= images[best].version)
                best = i;
        }
        if (images[best].load())
            return images[best].take();
        images[best].clear();
        yieldThread();
    }
}

} // namespace Boot

namespace Boot {
void initDevices();
void endDevices();
void startDisplay();
void waitForDisplay();
void endDisplay();
char *arguments[3] __attribute__((section(".bss"))) = {0};
}

namespace loader {
void execProgram(void *entry, int argc, char *argv[]);
}

// Europe boots in PAL; both Japanese and North American discs use NTSC.
int main() {
    Display::init(Display::bootMode);
    Boot::startDisplay();
    Boot::initDevices();
    ImageLoader::Source *image = Boot::selectImage();
    char path[128];
    strcpy(path, image->path());
    void *entry = Boot::CoreImage(image).load();
    Boot::waitForDisplay();
    Boot::endDisplay();
    Boot::endDevices();
    Display::shutdown();
    if (!entry)
        for (;;) {}

    Boot::arguments[0] = path;
    Boot::arguments[1] = Boot::bootOption;
    Boot::arguments[2] = 0;
    loader::prepareExec();
    loader::execProgram(entry, 2, Boot::arguments);
    return 0;
}

char Boot::bootOption[] = "hot";
