#include "core/menu/display_settings.h"
#include "gt3/edition.h"
#include "core/garage/garage_records.h"
#include "core/garage/garage_batch_shared.h"
#include "core/garage/status_slots.h"
#include "core/menu/records_menu_arg.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include <string.h>

CameraSlotInfo *cameraSlot(int index);

extern "C" void pglDisplayPosition(int x, int y);
extern "C" void restoreSelection__17GarageRecordBlock();
extern int raceStartupFlags[];
extern void setGarageOptionAndRestoreSelection(unsigned, unsigned);

// Everything ahead of the controller grid, copied as one block.
struct GarageStatusHeader {
    unsigned long fields[199];
};

GarageStatusCopy::GarageStatusCopy() {
    reset();
}

GarageStatusCopy *copyGarageStatus(GarageStatusCopy *dst, const GarageStatusCopy *src) {
    *reinterpret_cast<GarageStatusHeader *>(dst) = *reinterpret_cast<const GarageStatusHeader *>(src);
    dst->grid.copy(src->grid);
    GarageRecordBlock::restoreSelection();
    return dst;
}

void GarageStatusCopy::reset() {
    options[0] = 0;
    options[1] = 1;
    options[2] = 1;
    options[3] = 1;
    options[4] = 1;
    options[21] = 1;
    options[22] = 1;
    options[5] = 1;
    options[6] = 1;
    options[7] = 2;
    options[8] = 1;
    options[9] = 1;
    options[10] = 1;
    options[23] = 1;
    options[24] = 1;
    options[11] = 2;
    options[12] = 0;
    options[13] = 0;
    options[14] = 1;
    options[15] = 0;
    options[16] = 1;
    options[17] = 0;
    options[18] = 1;
    options[19] = 0;
    options[20] = 1;
#if GT3_SCREEN_POSITION_ADJUST
    screenOffsetX = 0;
    screenOffsetY = 0;
#endif
    memset(clearedOptions, 0, sizeof(clearedOptions));
    clearedTail = 0;
    for (int i = 0; i < 16; ++i) {
        cameraModes[i] = cameraSlot(i > 3 ? 0 : i)->mode;
    }
    volume = 0.1f;
    audioFlags[0] = 0;
    audioFlags[1] = 0;
    audioFlags[2] = 0;
    memset(clearedTable, 0, sizeof(clearedTable));
    playlist.reset();
    grid.reset();
}

#if GT3_SCREEN_POSITION_ADJUST
extern "C" void resetGarageStatusPal(PalGarageStatus *status) {
    status->reset();
    pglDisplayPosition(status->displayX * 2, status->displayY * 2);
    restoreSelection__17GarageRecordBlock();
}
#else
void resetGarageOptionsAndSelection(unsigned int param_0) {
    ((GarageStatusCopy *)param_0)->reset();
    GarageRecordBlock::restoreSelection();
}
#endif

void setGarageOptionAndRestoreSelection(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)param_0 = param_1;
    GarageRecordBlock::restoreSelection();
}

#if GT3_SCREEN_POSITION_ADJUST
void gt2k_menu::DisplaySettings::setHorizontal(int value) {
    this->horizontal = value;
    pglDisplayPosition(value * 2, this->vertical * 2);
}

void gt2k_menu::DisplaySettings::setVertical(int value) {
    this->vertical = value;
    pglDisplayPosition(this->horizontal * 2, value * 2);
}
#endif

int GarageRecordBlock::packedSize() {
    return statusGridPackedSize() + 1592;
}

const char *GarageRecordBlock::load(const void *source) {
    memcpy(this, source, SettingsBytes);
    const char *end = tail.load((const char *)source + SettingsBytes);
    restoreSelection();
#if GT3_SCREEN_POSITION_ADJUST
    // PAL reapplies DisplaySettings horizontal/vertical offsets after loading.
    applyPalDisplayPosition(this);
#endif
    return end;
}

char *GarageRecordBlock::write(void *dest) {
    captureSelection();
    memcpy(dest, this, SettingsBytes);
    return tail.write((char *)dest + SettingsBytes);
}

void GarageRecordBlock::restoreSelection() {
    gt2k_game::SoundConfig *config = &gt2k_game::getGameStatus()->soundConfig;
    raceStartupFlags[0] = config->reserved;
}

void GarageRecordBlock::captureSelection() {
    setGarageOptionAndRestoreSelection((unsigned)&gt2k_game::getGameStatus()->soundConfig, raceStartupFlags[0]);
}

#if GT3_SCREEN_POSITION_ADJUST
void applyPalDisplayPosition(void *) {
    gt2k_menu::DisplaySettings *ds0 =
        (gt2k_menu::DisplaySettings *)((unsigned char *)gt2k_game::getGameStatus() + 0x2ff38);
    int h = ds0->horizontal;
    gt2k_menu::DisplaySettings *ds1 =
        (gt2k_menu::DisplaySettings *)((unsigned char *)gt2k_game::getGameStatus() + 0x2ff38);
    int v = ds1->vertical;
    pglDisplayPosition(h * 2, v * 2);
}
#endif
