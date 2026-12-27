#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

// The compressed startup pictures differ between the disc releases.
namespace Boot {

#if GT3_STARTUP_IMAGE_SCEI
unsigned char startupImage[GT3_STARTUP_IMAGE_SIZE] = {
#include "content/startup_image_jp.inc"
};
#elif GT3_STARTUP_IMAGE_SCEE
unsigned char startupImage[GT3_STARTUP_IMAGE_SIZE] = {
#include "content/startup_image_eu.inc"
};
#else
unsigned char startupImage[GT3_STARTUP_IMAGE_SIZE] = {
#include "content/startup_image_us.inc"
};
#endif

}
