#ifdef __GNUG__
#pragma implementation "file.h"
#pragma implementation "file_list.h"
#endif
#include <new>
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/vram.h"
#include "core/menu/memorycard/directory_entry.h"
#include "core/menu/memorycard/file_link_pool.h"
#include "core/menu/memorycard/icon_colors.h"
#include "core/menu/memorycard/icon_draw.h"
#include "core/menu/memorycard/icon_model.h"
#include "core/menu/memorycard/icon_sys.h"
#include "core/menu/memorycard/labels.h"
#include "core/menu/object.h"
#include "core/menu/page_manager.h"
#include "core/save/memory_card.h"
#include "core/system/audio_rpc.h"
#include "core/system/database_io.h"
#include "core/system/iop_load_module.h"
#include "core/system/pdistd_heap.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/vu0_random.h"
#include "gt3/edition.h"
#include "loader/texture_set.h"
#include <string.h>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/reguration_result.h"
#include "core/menu/operator_list.h"
#include "core/menu/memorycard/file.h"
#include "core/menu/memorycard/file_list.h"

extern const char g_mcBaseDir[];
extern const char g_mcRegionCode[];
extern int regulationCarIndex(unsigned long carId);
extern int regulationCategoryIndex(unsigned long categoryId);
int databaseFileSize(const char *path, int mode, DatabaseIoContext *context);
void useStripTexture(PglTexture *texture);
IconModel *activeMemorycardPage(unsigned index);

namespace ee {
extern "C" void *memcpy(void *, const void *, unsigned);
}

extern const float iconTexCoords[4][2];
extern const float iconVertices[4][3];

extern "C" {

extern const char cardTitleSeparator[];

// Full-width EUC-JP character map for ASCII card titles (0x00..0x7f).
extern int fileCharCodes[128];

gt2k_menu::CardIconSys defaultIcon __attribute__((aligned(16), section(".bss")));

void *allocateHudVertices(int count);
void submitHudStrip(const void *vertices, const void *normals, const void *colors, const void *texCoords, int count);
void releaseMcIcon(void *icon, int skipSync);
IconModel *allocateIconModel(int port, const void *data, const IconLights *lights, IconModelError *error);
IconModel *loadCardIconModel(int page, const void *data, const IconLights *lights);
int sceCdReadClock(void *);
} // extern "C"

static inline int cardFormatProgressSteps() {
// Japan weights card formatting as 5 progress steps; export releases weight it as 2.
#if !GT3_SAVED_GAME_RESUME
    return 5;
#else
    return 2;
#endif
}

static inline void markEntryStale(gt2k_menu::MemorycardFile::Entry &entry) {
// Japan marks stale entries with -3; export releases preserve the original index via markStale().
#if !GT3_SAVED_GAME_RESUME
    entry.index = -3;
#else
    entry.markStale();
#endif
}

// A Shift-JIS lead byte covers two EUC rows. The second starts at
// trail byte 0x9f; the first skips 0x7f.
static inline int sjisToEuc(int code) {
    int cell = code & 0xff;
    int row = code & 0x3f00;
    int base = row << 1;
    if (cell >= 0x9f) {
        row = base + 0x1f82;
    } else {
        base += 0x1ee0;
        row = base + (cell < 0x7f);
    }
    return (row + cell) | 0x8080;
}

static inline int eucToSjis(int code) {
    int row = code & 0x7f00;
    int cell = code & 0x7f;
    row = ((row + 0x2100) >> 1) ^ 0xa000;
    if ((code & 0x100) == 0) {
        row -= 2;
    } else {
        row = row + 0x20 - (cell < 0x60);
    }
    return row + cell;
}

// Convert complete pairs in place, leaving single bytes and a dangling
// lead byte untouched.
void convertCardTitle(char *title) {
    for (;;) {
        int code = title[0];
        if (!code) {
            return;
        }
        if ((unsigned int)((code ^ (char)0xa0) - 0x21) < 0x3c) {
            int trail = title[1];
            if (!trail) {
                return;
            }
            code = sjisToEuc(((unsigned int)code << 8) | (unsigned char)trail);
            title[0] = code >> 8;
            title[1] = code;
            title += 2;
        } else {
            title++;
        }
    }
}

void encodeCardTitle(char *title) {
    for (;;) {
        int code = title[0];
        if (!code) {
            return;
        }
        if (code & 0x80) {
            int trail = title[1];
            if (!trail) {
                return;
            }
            code = eucToSjis(((unsigned int)code << 8) | (unsigned char)trail);
            title[0] = code >> 8;
            title[1] = code;
            title += 2;
        } else {
            title++;
        }
    }
}

extern "C" void encodeCardTitleSjis(char *out, const signed char *text) {
    int c;
    while ((c = *text++) != 0) {
        int code = fileCharCodes[c];
        out[0] = code >> 8;
        out[1] = code;
        out += 2;
    }
    *out = 0;
}

namespace gt2k_menu {

extern const char g_mcDefaultName[];

char g_mcRegionDir[13] = { 0 };

int decodeBcd(int value) {
    return value % 16 + (value / 16) * 10;
}

struct CardClock {
    unsigned char status, second, minute, hour, reserved, day, month, year;
};

struct CardDates {
    unsigned long header;
    CardTimestamp created, modified;
    int setCurrentTime();
};

extern int readSystemClock(CardClock *);

int CardDates::setCurrentTime() {
    CardClock clock;
// The Japanese release polls the drive clock and can fail; later releases copy
// the system clock, which is always available.
#if !GT3_SDK_224
    int retries;
    for (retries = 0; retries < 4; ++retries) {
        if (sceCdReadClock(&clock)) break;
        setPageMode(20);
    }
    if (retries == 4 || clock.status) {
        created.fields.reserved = 0;
        created.fields.second = 0;
        created.fields.minute = 0;
        created.fields.hour = 0;
        created.fields.day = 0;
        created.fields.month = 0;
        created.fields.year = 0;
        modified = created;
        return 0;
    }
#else
    readSystemClock(&clock);
#endif
    created.fields.reserved = 0;
    created.fields.second = decodeBcd(clock.second);
    created.fields.minute = decodeBcd(clock.minute);
    created.fields.hour = decodeBcd(clock.hour);
    created.fields.day = decodeBcd(clock.day);
    created.fields.month = decodeBcd(clock.month);
    created.fields.year = decodeBcd(clock.year) + 2000;
    modified = created;
    return 1;
}

#if GT3_SAVED_GAME_RESUME
// Keep stale directory indices distinct from the small negative status codes.
void MemorycardFile::Entry::markStale() {
    if (index >= 0)
        index = -1024 - index;
}

int MemorycardFile::Entry::originalIndex() const {
    return -1024 - index;
}
#endif

MemorycardFile::MemorycardFile() {
    m_entry.index = -1;
    m_entry.name[0] = 0;
    m_status = -1;
    m_ready = 1;
    m_visible = 1;
    m_retries = 0;
}

MemorycardFile::MemorycardFile(const Entry &entry) {
    m_entry = entry;
    char *name = m_entry.name;
    m_status = -1;
    m_ready = 0;
    m_visible = 0;
    m_retries = 0;
    name[32] = 0;
}

// A copy keeps the state but never joins its source's list.
MemorycardFile::MemorycardFile(const MemorycardFile &other) {
    m_entry = other.m_entry;
    m_status = other.m_status;
    m_ready = other.m_ready;
    m_visible = other.m_visible;
    m_retries = other.m_retries;
    m_prev = 0;
    m_next = 0;
}

MemorycardFile::~MemorycardFile() {}

char *MemorycardFile::buildFilePath(char *out) const {
    out[0] = '/';
    strcpy(out + 1, m_entry.name);
    strcat(out + 1, "/");
    strcat(out + 1, m_entry.name);
    return out;
}

const char *MemorycardFile::getInfoName() const {
    return "info_other";
}

void MemorycardFile::filter(int type, long, long, int, int) {
    if (!type)
        m_visible = 1;
    else
        m_visible = 0;
}

struct CardDirectory {
    char data[52];
    char name[33];
};

union DirectoryEntry { McDirEntry file; unsigned long words[8]; };

int readDirectoryFiles(CardDirectory *dir, int handle, DirectoryEntry *out) {
    char pattern[80];
    DirectoryEntry entries[20];
    pattern[0] = '/';
    strcpy(pattern + 1, dir->name);
    strcat(pattern + 1, "/*");
    if (mcSyncGetDir(handle, pattern, &entries[0].file, 0, 20) != 0) return -1;
    int count = mcGetDirEntryValid(handle);
    int used = 0;
    for (int i = 0; i < count; ++i) {
        DirectoryEntry *entry = &entries[i];
        if (strcmp(".", entry->file.entryName) && strcmp("..", entry->file.entryName))
            out[used++] = *entry;
    }
    return used;
}

extern "C" int processEntry(CardDirectory *dir, int handle, int *outBlocks);

extern "C" void readCardFileSize(char *pageObj, void *arg) {
    processEntry(reinterpret_cast<CardDirectory *>(pageObj), reinterpret_cast<int>(arg),
                 reinterpret_cast<int *>(pageObj + 88));
}

extern "C" int processEntry(CardDirectory *dir, int handle, int *outBlocks) {
    struct { DirectoryEntry files[18]; } entries;
    int count = readDirectoryFiles(dir, handle, entries.files);
    if (count < 0) return 0;
    int blocks = 0;
    for (int i = 0; i < count; ++i)
        blocks += (entries.files[i].file.fileSizeByte + 1023) >> 10;
    blocks += (count + 1) / 2;
    blocks += 1;
    *outBlocks = blocks;
    return 1;
}

int getFileBlocks(const MemorycardFile *file, int handle) {
    char path[80];
    McDirEntry entry;
    file->buildFilePath(path);
    if (mcSyncGetDir(handle, path, &entry, 0, 1) != 0) {
        return -1;
    }
    if (mcGetDirEntryValid(handle) != 1) {
        return -1;
    }
    return (entry.fileSizeByte + 1023) >> 10;
}

int deleteDirectory(CardDirectory *dir, int handle, void (*progress)(float, void *), void *userData) {
    char pattern[80];
    DirectoryEntry entries[18];
    float pct = 0.1f;
    if (progress) progress(pct, userData);
    int count = readDirectoryFiles(dir, handle, entries);
    if (count < 0) return 0;
    float step = (0.9f - 0.1f) / static_cast<float>(count);
    for (int i = 0; i < count; ++i) {
        pct += step;
        if (progress) progress(pct, userData);
        pattern[0] = '/';
        strcpy(pattern + 1, dir->name);
        strcat(pattern + 1, "/");
        strcat(pattern + 1, entries[i].file.entryName);
        if (mcSyncDelete(handle, pattern) != 0) return 0;
    }
    pct = 1.0f;
    if (progress) progress(pct, userData);
    pattern[0] = '/';
    strcpy(pattern + 1, dir->name);
    if (mcSyncDelete(handle, pattern) != 0) return 0;
    if (progress) progress(pct, userData);
    return 1;
}

int copyDirectory(CardDirectory *dir, int srcHandle, int dstHandle, int overwrite,
                  int format, void (*progress)(float, void *), void *userData) {
    char pattern[80];
    DirectoryEntry entries[18];
    float pct = 0.0f;
    if (format) {
// Japan allocates 30% of copy progress to card formatting; export releases allocate 25%.
#if !GT3_SAVED_GAME_RESUME
        pct = 0.3f;
#else
        pct = 0.25f;
#endif
        if (progress) progress(pct, userData);
        if (mcGetFormatted(dstHandle) != 0) return 0;
        if (mcSyncFormat(dstHandle) != 0) return 0;
    }
    if (overwrite) {
        pct += 0.2f;
        if (progress) progress(pct, userData);
        if (!deleteDirectory(dir, dstHandle, 0, 0)) return 0;
    }
    pct += 0.1f;
    if (progress) progress(pct, userData);
    int count = readDirectoryFiles(dir, srcHandle, entries);
    if (count < 0) return 0;
    pct += 0.1f;
    if (progress) progress(pct, userData);
    pattern[0] = '/';
    strcpy(pattern + 1, dir->name);
    if (mcSyncMkdir(dstHandle, pattern) != 0) return 0;
    float fileStep = (1.0f - pct - 0.05f) / static_cast<float>(count);
    for (int i = 0; i < count; ++i) {
        pattern[0] = '/';
        strcpy(pattern + 1, dir->name);
        int offset = 0;
        strcat(pattern + 1, "/");
        float chunkStep = fileStep;
        strcat(pattern + 1, entries[i].file.entryName);
        int size = entries[i].file.fileSizeByte;
        unsigned char *buffer = static_cast<unsigned char *>(__builtin_alloca(0x10000));
        if (size != 0) chunkStep /= static_cast<float>(size);
        do {
            int chunk = size > 0x10000 ? 0x10000 : size;
            if (size != 0) {
                pct += chunkStep * static_cast<float>(chunk);
            } else {
                pct += chunkStep;
            }
            if (progress) progress(pct, userData);
            if (mcSyncReadFile(srcHandle, pattern, buffer, offset, chunk) != 0) return 0;
            if (offset != 0) {
                if (mcSyncWriteFileAt(dstHandle, pattern, buffer, offset, chunk) != 0) return 0;
            } else {
                if (mcSyncWriteFile(dstHandle, pattern, buffer, chunk) != 0) return 0;
            }
            offset += 0x10000;
            size -= 0x10000;
        } while (size > 0);
    }
    pct = 1.0f;
    if (progress) progress(pct, userData);
    pattern[0] = '/';
    strcpy(pattern + 1, dir->name);
    if (mcSyncSetFileInfo(dstHandle, pattern, reinterpret_cast<unsigned char *>(dir) + 24, 4) != 0) return 0;
    if (progress) progress(pct, userData);
    return 1;
}

int checkFileExists(const MemorycardFile *file, int handle) {
    char path[48];
    McDirEntry entry;
    path[0] = '/';
    strcpy(path + 1, const_cast<MemorycardFile *>(file)->entry().name);
    if (mcSyncGetDir(handle, path, &entry, 0, 1) != 0) {
        return -1;
    }
    return mcGetDirEntryValid(handle);
}

MemorycardPS1File::MemorycardPS1File() {}

MemorycardPS1File::MemorycardPS1File(const Entry &entry) : MemorycardFile(entry) {
    m_header.title[0] = 0;
}

int MemorycardPS1File::readMetadata(int port) {
    char path[80];
    if (mcSyncReadFile(port, buildFilePath(path), &m_header, 0, sizeof(m_header))) return 0;
    if (mcGetLastReadBytes(port) < (int)sizeof(m_header)) return 0;
    m_header.titleEnd = 0;
    convertCardTitle(title());
    m_ready = 1;
    return 1;
}

} // namespace gt2k_menu

const float iconTexCoords[4][2] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}};
const float iconVertices[4][3] = {{-1.0f, -1.0f, 0.0f}, {1.0f, -1.0f, 0.0f}, {-1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 0.0f}};

namespace gt2k_menu {

void MemorycardPS1File::drawIcon(const IconDrawParams *params) {
    if (!isReady()) {
        params->drawFlat(6);
        return;
    }
    int frame = (int)(params->time / 0.17f) % (m_header.display & 15);
    // 16x16 four-bit pixels at block 0, a 16-bit palette at block 1, clamped at the edges.
    PglTexture texture = {{0x2010002111404000UL}, {0x60}, {0}, {0}, {5}};
    pdistd::TextureTransfer *transfers = (pdistd::TextureTransfer *)allocateHudVertices(2);
    transfers[0].pixels = m_header.frames[frame];
    transfers[0].dbp = 0;
    transfers[0].dbw = 1;
    transfers[0].psm = 20;
    transfers[0].width = 16;
    transfers[0].height = 16;
    transfers[1].pixels = m_header.palette;
    transfers[1].dbp = 1;
    transfers[1].dbw = 1;
    transfers[1].psm = 2;
    transfers[1].width = 8;
    transfers[1].height = 2;
    pdistd::TextureSet *table = (pdistd::TextureSet *)allocateHudVertices(3);
    table->header = 0x31786554 /* "Tex1" */;
    table->baseBlock = 0;
    table->blockCount = 2;
    table->texCount = 1;
    table->transferCount = 2;
    table->textures = (pdistd::TextureEntry *)&texture;
    table->transfers = transfers;
    table->extraTable = 0;
    table->animSet = 0;
    gVramPool.uploadTexTable((TexTable *)table);
    useStripTexture((PglTexture *)table->textures);
    pglPushMatrix();
    pglDisable(5);
    pglDisable(4);
    translateModel(params->x, params->y, 0.0f);
    scaleModel(params->width * 0.5f, params->height * 0.5f, 1.0f);
    pglColor4f(params->color.r * 2.0f, params->color.g * 2.0f, params->color.b * 2.0f, params->color.a * 2.0f);
    submitHudStrip(iconVertices, 0, 0, iconTexCoords, 4);
    pglPopMatrix();
}

MemorycardPS2File::MemorycardPS2File() {}

MemorycardPS2File::MemorycardPS2File(const Entry &entry) : MemorycardFile(entry) {
    m_icon.title[0] = 0;
}

MemorycardPS2File::MemorycardPS2File(const MemorycardPS2File &other) : MemorycardFile(other) {
    m_icon = other.m_icon;
}

int MemorycardPS2File::titleSize() const {
    int offset = m_icon.lineBreak;
    if (offset < 2 || offset > 32)
        offset = 64;
    return offset;
}

char *padTitle(char *out, int width) {
    width = (width + 3) / 4;
    for (int i = 0; i < width; ++i) {
        *out++ = ' ';
    }
    return out;
}

void MemorycardPS2File::compactTitle() {
    int split = -1;
    char *start = title();
    char *out = start;
    char *p = start;
    int offset = titleSize();
    int spaces = 0;
    unsigned char c;
    while ((c = *p++) != 0) {
        if (c < 128) {
            if (c == ' ') ++spaces;
            else {
                if (spaces) {
                    out = padTitle(out, spaces);
                    spaces = 0;
                }
                *out++ = c;
            }
        } else {
            unsigned char trail = *p++;
            if (c == 0xa1 && (trail == 0xa0 || trail == 0xa1)) spaces += 2;
            else {
                if (spaces) {
                    out = padTitle(out, spaces);
                    spaces = 0;
                }
                *out++ = c;
                if (!trail) break;
                *out++ = trail;
            }
        }
        if (split < 0 && p - start >= offset) split = out - start;
    }
    *out = 0;
    m_icon.lineBreak = split;
}

int MemorycardPS2File::readMetadata(int handle) {
    char path[80];
    path[0] = '/';
    strcpy(path + 1, entry().name);
    strcat(path + 1, "/");
    strcat(path + 1, "icon.sys");
    if (mcSyncReadFile(handle, path, &m_icon, 0, sizeof(m_icon)) != 0) {
        return 0;
    }
    if (mcGetLastReadBytes(handle) < (int)sizeof(m_icon)) {
        return 0;
    }
    m_icon.title[64] = 0;
    m_icon.models[0][32] = 0;
    m_icon.models[1][32] = 0;
    m_icon.models[2][32] = 0;
    convertCardTitle(title());
    compactTitle();
    m_ready = 1;
    return 1;
}

int MemorycardPS2File::writeIconSys(int port) {
    char path[80];
    char buffer[964];
    path[0] = '/';
    strcpy(path + 1, m_entry.name);
    strcat(path + 1, "/");
    strcat(path + 1, "icon.sys");
    char *data = buffer;
    ee::memcpy(data, &m_icon, sizeof(m_icon));
    for (unsigned i = sizeof(m_icon); i < sizeof(buffer); ++i)
        data[i] = 0;
    encodeCardTitle(data + 192);
    return mcSyncWriteFile(port, path, data, sizeof(buffer)) == 0;
}

int MemorycardPS2File::writeIconModels(int port, const char **sources) {
    char path[80];
    int count = 0;
    while (count < 3 && sources[count]) ++count;
    int i;
    for (i = 0; i < count; ++i) {
        char *name = m_icon.models[i];
        pdistd::sprintf(name, "icon%d.ico", i < count ? i : count - 1);
        path[0] = '/';
        strcpy(path + 1, m_entry.name);
        strcat(path + 1, "/");
        strcat(path + 1, name);
        int size = databaseFileSize(sources[i], 1, &databaseIoContext);
        void *storage = __builtin_alloca(size + 128);
        void *data = reinterpret_cast<void *>((reinterpret_cast<int>(storage) + 63) & ~63);
        readDatabaseFile(sources[i], data, 0, 1, &databaseIoContext);
        if (mcSyncWriteFile(port, path, data, size))
            return 0;
    }
    for (; i < 3; ++i)
        pdistd::sprintf(m_icon.models[i], "icon%d.ico", count - 1);
    return 1;
}

bool MemorycardFile::mkdir(int port) const {
    char path[34];
    path[0] = '/';
    strcpy(path + 1, m_entry.name);
    return mcSyncMkdir(port, path) == 0;
}

void MemorycardPS2File::setTitle(const char *text) {
    char *out = title();
    const char *p = text;
    char c;
    while ((c = *p++) != 0) {
        if (c == 10)
            m_icon.lineBreak = p - text - 1;
        else
            *out++ = c;
    }
    *out = 0;
}

MemorycardOtherPS2File::MemorycardOtherPS2File() : m_iconRef(0), m_iconLoaded(0) {}

MemorycardOtherPS2File::MemorycardOtherPS2File(const Entry &entry)
    : MemorycardPS2File(entry), m_iconRef(0), m_iconLoaded(0) {}

MemorycardOtherPS2File::MemorycardOtherPS2File(const MemorycardOtherPS2File &other)
    : MemorycardPS2File(other), m_iconRef(other.m_iconRef), m_iconLoaded(other.m_iconLoaded) {
    if (m_iconRef)
        ++m_iconRef->references;
}

MemorycardOtherPS2File::~MemorycardOtherPS2File() {
    if (m_iconRef)
        releaseIcon(0);
}

int MemorycardOtherPS2File::loadIcon(int port, int variant) {
    if (!isReady()) {
        m_iconLoaded = 1;
        return 1;
    }
    if (m_iconRef && (!variant || !strcmp(m_icon.models[variant], m_icon.models[0]))) return 1;
    char path[80];
    path[0] = '/';
    strcpy(path + 1, m_entry.name);
    strcat(path + 1, "/");
    strcat(path + 1, m_icon.models[variant]);
    McDirEntry entry;
    if (mcSyncGetDir(port, path, &entry, 0, 1)) return 0;
    if (mcGetDirEntryValid(port) != 1) return 0;
    int size = entry.fileSizeByte;
    if (size > 0x195d4c) {
        m_iconLoaded = 1;
        return 1;
    }
    if (size <= 0) {
        m_iconLoaded = 1;
        return 1;
    }
    void *data = pdistd::malloc(size);
    if (!data) {
        m_iconLoaded = 1;
        return 1;
    }
    if (mcSyncReadFile(port, path, data, 0, size)) {
        pdistd::free(data);
        return 0;
    }
    IconLights lights(m_icon.lightDirections, m_icon.lightColors, &m_icon.ambient);
    IconModel *model;
    if (!variant) {
        IconModelError error = ICON_MODEL_OK;
        m_iconRef = allocateIconModel(port, data, &lights, &error);
        pdistd::free(data);
        if (!m_iconRef) {
            if (error == ICON_MODEL_INVALID) m_iconLoaded = 1;
            return 1;
        }
        m_iconLoaded = 1;
        model = m_iconRef;
    } else {
        model = loadCardIconModel(0, data, &lights);
        pdistd::free(data);
        if (!model) return 0;
    }
    if (model) {
        setIconColors(reinterpret_cast<unsigned *>(model),
                      &m_icon.background[0].color, &m_icon.background[1].color,
                      &m_icon.background[2].color, &m_icon.background[3].color, m_icon.alpha);
    }
    return 1;
}

void MemorycardOtherPS2File::clearIconLoaded() {
    if (m_iconRef)
        m_iconRef->loaded = 0;
}

void MemorycardOtherPS2File::releaseIcon(int skipSync) {
    if (m_iconRef != 0) {
        releaseMcIcon(m_iconRef, skipSync);
    }
    m_iconRef = 0;
    m_iconLoaded = 0;
}

void MemorycardOtherPS2File::drawIcon(const IconDrawParams *params) {
    IconModel *model = m_iconRef;
    if (params->variant > 0) {
        model = activeMemorycardPage(0);
        if (!model) model = m_iconRef;
    }
    if (model) {
        if (model->loaded)
            drawIconModel(model, params->x, params->y, params->width, params->height,
                          params->color.r, params->color.g, params->color.b, params->color.a, params->time);
    } else {
        params->drawFlat(5);
    }
}

MemorycardDamageFile::MemorycardDamageFile() {}

MemorycardDamageFile::MemorycardDamageFile(const Entry &entry) : MemorycardFile(entry) {
    Entry *stored = &m_entry;
    *reinterpret_cast<unsigned short *>(stored->attributes + 24) |= CARD_FILE_COPY_PROTECTED;
}

char *MemorycardDamageFile::title() {
#if GT3_LOCALIZED_TEXT
    return const_cast<char *>(DAMAGED_FILE_LABEL);
#else
// Title of a damaged memory card file: EUC-JP for "damaged data".
    return "\xc7\xcb\xc2\xbb\xa5\xc7\xa1\xbc\xa5\xbf";
#endif
}

void MemorycardDamageFile::drawIcon(const IconDrawParams *event) {
    event->drawFlat(7);
}

// The placeholder entry clears a copy of its directory record, so the record
// inside the file keeps whatever the allocation held.
MemorycardDummyFile::MemorycardDummyFile() {
    m_entry.index = -2;
    struct FileDirRecord { McDirEntry entry; } __attribute__((aligned(8)));
    const FileDirRecord *stored = reinterpret_cast<const FileDirRecord *>(m_entry.attributes + 4);
    FileDirRecord record(*stored);
    record.entry.attrFile = 0;
    record.entry.fileSizeByte = 0;
    *(long *)&record.entry.create = 0;
    *(long *)&record.entry.modify = 0;
}

char *MemorycardDummyFile::title() {
    return const_cast<char *>(g_mcDefaultName);
}

extern const char g_mcDefaultName[4] __attribute__((aligned(8), section(".sdata"))) = "";

void MemorycardDummyFile::drawIcon(const IconDrawParams *event) {
    event->drawFlat(9);
}

const char *MemorycardDummyFile::getInfoName() const {
    return 0;
}

#if GT3_SAVED_GAME_RESUME
void MemorycardDeletedFile::drawIcon(const IconDrawParams *params) {
    params->drawFlat(12);
}
#endif

MemorycardGT3File::MemorycardGT3File() {
    m_icon = defaultIcon;
    m_metadataReady = 1;
}

MemorycardGT3File::MemorycardGT3File(const Entry &entry) : MemorycardPS2File(entry) {
    m_icon = defaultIcon;
    m_metadataReady = 0;
}

MemorycardGT3File::~MemorycardGT3File() {}

} // namespace gt2k_menu

extern "C" {

struct IconSysBuffer {
    unsigned char storage[1088];
    IconSysBuffer() {}
    ~IconSysBuffer() {}
    gt2k_menu::CardIconSys *aligned() {
        return reinterpret_cast<gt2k_menu::CardIconSys *>((reinterpret_cast<int>(storage) + 63) & ~63);
    }
};

void loadDefaultIcon() {
    IconSysBuffer buffer;
    unsigned char *p = buffer.storage;
    for (unsigned i = 0; i < sizeof(buffer.storage); ++i) *p++ = 0;
    gt2k_menu::CardIconSys *icon = buffer.aligned();
    readDatabaseFile("menu/icon/icon.sys", icon, 0, 1, &databaseIoContext);
    defaultIcon = *icon;
}

} // extern "C"

/* The digits of a file name's key, six bits each. */
const char *g_mcBase64Chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-";

namespace gt2k_menu {

const char *getMcRegionDir() {
    if (g_mcRegionDir[0] == '\0') {
        strcpy(g_mcRegionDir, g_mcBaseDir);
        strcat(g_mcRegionDir, g_mcRegionCode);
    }
    return g_mcRegionDir;
}

const char *getMcEntryName(const char *entry) {
    return entry + 12;
}

int matchesMcRegionDir(const char *path) {
    const char *dir = getMcRegionDir();
    while (*dir != '\0') {
        if (*dir++ != *path++) {
            return 0;
        }
    }
    return 1;
}

int getMcEntryPrefix(const char *entry) {
    return entry[12];
}

void buildMcSearchPattern(char *dst, int prefix) {
    *dst = '/';
    strcpy(dst + 1, getMcRegionDir());
    dst += 13;
    if (prefix >= 0) {
        *dst++ = (char)prefix;
    }
    *dst++ = '*';
    *dst = '\0';
}

int decodeBase64Char(char ch) {
    if (ch == '\0') {
        return -1;
    }
    const char *p = strchr(g_mcBase64Chars, ch);
    if (p == 0) {
        return -1;
    }
    return p - g_mcBase64Chars;
}

char getMcBase64Char(int index) {
    return g_mcBase64Chars[index];
}

long decodeBase64Id(const char *name) {
    const char *p = name + 13;
    long value = 0;
    long scale = 1;
    for (int i = 0; i < 7; ++i) {
        int digit = decodeBase64Char(*p++);
        if (digit < 0) {
            return -1;
        }
        value += scale * digit;
        scale <<= 6;
    }
    return value;
}

extern "C" void buildSaveName(char *out, signed char type, long key) {
    strcpy(out, getMcRegionDir());
    out += 12;
    *out++ = type;
    for (int i = 0; i < 7; ++i) {
        *out++ = getMcBase64Char(key & 63);
        key >>= 6;
    }
    *out = 0;
}

int MemorycardGT3File::chooseName(int port, signed char type) {
    long key = computeId() & 0x3fffffff;
    long suffix = static_cast<long>(vu0Random() * 4095.0f);
    for (int i = 0; i < 4096; ++i, ++suffix) {
        McDirEntry entry;
        gt2k_menu::buildSaveName(m_entry.name, type, key | ((suffix & 0xfff) << 30));
        if (mcSyncGetDir(port, m_entry.name, &entry, 0, 1)) return 0;
        if (!mcGetDirEntryValid(port)) return 1;
    }
    return 0;
}

int decodeIdField1(const char *name) {
    long id = decodeBase64Id(name);
    if (id < 0) {
        return -1;
    }
    return (int)((id >> 12) & 0x1ff);
}

int decodeIdField0(const char *name) {
    long id = decodeBase64Id(name);
    if (id < 0) {
        return -1;
    }
    return (int)(id & 0xfff);
}

int decodeIdField2(const char *name) {
    long id = decodeBase64Id(name);
    if (id < 0) {
        return -1;
    }
    return (int)((id >> 21) & 0x1f);
}

int decodeIdField3(const char *name) {
    long id = decodeBase64Id(name);
    if (id < 0) {
        return -1;
    }
    return (int)((id >> 26) & 0xf);
}

extern "C" int countCardFiles(int port, signed char type) {
    char pattern[48];
    unsigned long entries[128];
    buildMcSearchPattern(pattern, type);
    int total = 0;
    int count;
    do {
        if (mcSyncGetDir(port, pattern, reinterpret_cast<McDirEntry *>(entries), 0, 16))
            return -1;
        count = mcGetDirEntryValid(port);
        total += count;
    } while (count >= 16);
    return total;
}

char *MemorycardFile::buildThumbnailPath(char *out) const {
    out[0] = '/';
    strcpy(out + 1, m_entry.name);
    strcat(out + 1, "/thumbnail");
    return out;
}

int MemorycardGT3File::readMetadata(int port) {
    char path[80];
    buildThumbnailPath(path);
    if (mcSyncReadFile(port, path, &m_metadata, 0, sizeof(m_metadata)))
        return 0;
    if (mcGetLastReadBytes(port) < (int)sizeof(m_metadata))
        return 0;
    m_ready = 1;
    m_metadataReady = 1;
    return 1;
}

extern "C" void estimateSaveClusters(MemorycardGT3File *file, int size) {
    int clusters = (size + 1023) / 1024;
    clusters += 2;
    int count = 0;
    const char **models = file->iconModels();
    while (*models) {
        int bytes = databaseFileSize(*models++, 1, &databaseIoContext);
        clusters += (bytes + 1023) / 1024;
        ++count;
    }
    clusters += (count + 4) / 2;
    ++clusters;
    file->setStatus(clusters);
}

int MemorycardGT3File::writeCardFile(int port, void *data, int size, signed char type,
        int format, GameProgress progress, void *context, int generateName) {
    MemorycardOperation *arg = static_cast<MemorycardOperation *>(context);
    char path[80];
    int total = 4;
    int step = 0;
    if (format) {
        const int formatSteps = cardFormatProgressSteps();
        total += formatSteps;
        step += formatSteps;
        if (progress) progress(arg, (float)step / total);
        if (mcGetFormatted(port) || mcSyncFormat(port)) return 0;
    }
    if (entryIndex() == -1) {
        total += 5;
        step += 1;
        if (progress) progress(arg, (float)step / total);
        if (generateName && !chooseName(port, type)) return 0;
        step += 1;
        if (progress) progress(arg, (float)step / total);
        if (!mkdir(port)) return 0;
        step += 2;
        if (progress) progress(arg, (float)step / total);
        if (!writeIconModels(port, iconModels())) return 0;
        step += 1;
        if (progress) progress(arg, (float)step / total);
        if (!writeIconSys(port)) return 0;
    } else if (entryIndex() < 0) {
        return 0;
    } else if (generateName) {
        total += 5;
        step += 1;
        if (progress) progress(arg, (float)step / total);
        step += 1;
        if (progress) progress(arg, (float)step / total);
        char oldName[33], oldPath[80];
        strcpy(oldName, m_entry.name);
        buildFilePath(oldPath);
        step += 1;
        if (progress) progress(arg, (float)step / total);
        if (!chooseName(port, type)) {
            strcpy(m_entry.name, oldName);
            return 0;
        }
        step += 1;
        if (progress) progress(arg, (float)step / total);
        if (mcSyncDelete(port, oldPath)) return 0;
        step += 1;
        if (progress) progress(arg, (float)step / total);
        if (mcSyncRename(port, oldName, m_entry.name)) return 0;
    }
    step += 3;
    if (progress) progress(arg, (float)step / total);
    buildFilePath(path);
    if (mcSyncWriteFile(port, path, data, size)) return 0;
    step += 1;
    if (progress) progress(arg, (float)step / total);
    buildThumbnailPath(path);
    if (mcSyncWriteFile(port, path, &m_metadata, sizeof(m_metadata))) return 0;
    if (progress) progress(arg, (float)step / total);
    return 1;
}

void *MemorycardGT3File::read(int port, GameProgress progress, void *context) {
    MemorycardOperation *arg = static_cast<MemorycardOperation *>(context);
    char path[80];
    McDirEntry entry;
    mcTakeResult(port);
    if (entryIndex() < 0) return 0;
    if (progress) progress(arg, 0.1f);
    buildFilePath(path);
    if (mcSyncGetDir(port, path, &entry, 0, 1)) return 0;
    if (mcGetDirEntryValid(port) != 1) return 0;
    int size = entry.fileSizeByte;
    if (progress) progress(arg, 1.0f);
    void *data = pdistd::memalign(64, size);
    if (!data) return 0;
    if (mcSyncReadFile(port, path, data, 0, size)) {
        pdistd::free(data);
        return 0;
    }
    if (progress) progress(arg, 1.0f);
    return data;
}

void *MemorycardGT3File::readDemo(GameProgress callback, void *context) {
    MemorycardOperation *arg = static_cast<MemorycardOperation *>(context);
    if (callback) callback(arg, 1.0f);
    void *result = readDatabaseFile(m_entry.name, 0, 0, 1, &databaseIoContext);
    if (callback) callback(arg, 1.0f);
    return result;
}

typedef void (*ProgressCallback)(void *, float);

int renameCardThumbnail(MemorycardFile *file, int handle, const char *name,
                        ProgressCallback callback, void *arg) {
    char path[80];
    if (callback) callback(arg, 1.0f);
    strcpy(reinterpret_cast<char *>(file) + 600, name);
    file->buildThumbnailPath(path);
    if (mcSyncWriteFile(handle, path, reinterpret_cast<char *>(file) + 560, 96) != 0) return 0;
    if (callback) callback(arg, 1.0f);
    return 1;
}

MemorycardGameFile::MemorycardGameFile() {
    strcpy(m_entry.name, getMcRegionDir());
    strcat(m_entry.name, "GAMEDATA");
}

MemorycardGameFile::MemorycardGameFile(const Entry &entry) : MemorycardGT3File(entry) {}

void buildGameSearchPattern(char *dst) {
    buildMcSearchPattern(dst, 'G');
}

void MemorycardGameFile::drawIcon(const IconDrawParams *event) {
    event->drawFlat(1);
}

const char *MemorycardGameFile::getInfoName() const {
    return "info_game";
}

extern "C" {
const char *gameIconPath __attribute__((aligned(8))) = "menu/icon/ICON_a_spec.ico";
}

const char **MemorycardGameFile::iconModels() {
    return &gameIconPath;
}

int MemorycardGameFile::write(int port, void *data, int size, int format, GameProgress callback, void *arg) {
#if !GT3_LOCALIZED_TEXT
    setTitle("\xa3\xc7\xa3\xd4\xa3\xb3\xa5\xb2\xa1\xbc\xa5\xe0\xa5\xc7\xa1\xbc\xa5\xbf\n");
#else
    char title[256];
    pdistd::sprintf(title, "%s\n", MemoryCardTranslations[10]);
    setTitle(title);
#endif
    return writeCardFile(port, data, size, 'G', format, callback, arg, 0);
}

long MemorycardGameFile::computeId() const {
    return 0;
}

void MemorycardGameFile::filter(int type, long, long, int, int) {
    if (type == 'G' || !type)
        m_visible = true;
    else
        m_visible = false;
}

MemorycardReplayFile::MemorycardReplayFile() {}

MemorycardReplayFile::MemorycardReplayFile(const Entry &entry) : MemorycardGT3File(entry) {}

void buildReplaySearchPattern(char *dst) {
    buildMcSearchPattern(dst, 'R');
}

void MemorycardReplayFile::drawIcon(const IconDrawParams *event) {
    event->drawFlat(2);
}

const char *MemorycardReplayFile::getInfoName() const {
    return "info_replay";
}

extern "C" {
const char *replayIconPath __attribute__((aligned(8))) = "menu/icon/ICON_full.ico";
extern const char cardTitleSeparator[] __attribute__((aligned(8))) = "\n";
}

const char **MemorycardReplayFile::iconModels() {
    return &replayIconPath;
}

int MemorycardReplayFile::write(int port, void *data, int size, int format, GameProgress callback, void *arg) {
    char title[80], encoded[80], name[48];
// Japan uses fixed EUC-JP replay title; export releases look it up in MemoryCardTranslations.
#if !GT3_LOCALIZED_TEXT
    strcpy(title, "\xa3\xc7\xa3\xd4\xa3\xb3\xa5\xea\xa5\xd7\xa5\xec\xa5\xa4\xa5\xc7\xa1\xbc\xa5\xbf\xa1\xa1");
#else
    strcpy(title, MemoryCardTranslations[11]);
#endif
    strcat(title, ::cardTitleSeparator);
    strncpy(name, comment(), 16);
    name[16] = 0;
    encodeCardTitleSjis(encoded, reinterpret_cast<signed char *>(name));
    strcat(title, encoded);
    setTitle(title);
    return writeCardFile(port, data, size, 'R', format, callback, arg, 1);
}

long MemorycardReplayFile::computeId() const {
    int category = regulationCategoryIndex(m_metadata.replayKey);
    int car = regulationCarIndex(m_metadata.sharedKey);
    int id = (category << 12) | (m_metadata.variant << 26);
    id |= (m_metadata.category << 21) | car;
    return id;
}

void MemorycardReplayFile::filter(int type, long firstKey, long secondKey,
        int category, int variant) {
    if ((type == 'R' &&
         (!firstKey || firstKey == m_metadata.replayKey) &&
         (!secondKey || secondKey == m_metadata.sharedKey) &&
         (!category || category == m_metadata.category) &&
         (!variant || variant == m_metadata.variant)) || !type)
        m_visible = 1;
    else
        m_visible = 0;
}

MemorycardBestlapReplayFile::MemorycardBestlapReplayFile() {}

MemorycardBestlapReplayFile::MemorycardBestlapReplayFile(const Entry &entry) : MemorycardGT3File(entry) {}

void buildBestlapSearchPattern(char *dst) {
    buildMcSearchPattern(dst, 'B');
}

void MemorycardBestlapReplayFile::drawIcon(const IconDrawParams *event) {
    bool special = (unsigned)m_metadata.category - 9 < 6;
    gt2k_menu::MemorycardIconSet *icons = event->icons;
    icons->setPosition(event->x, event->y);
    icons->setSize(event->width, event->height);
    icons->setColor(event->color.r, event->color.g, event->color.b, event->color.a);
    if (special)
        icons->draw(10);
    else
        icons->draw(3);
}

const char *MemorycardBestlapReplayFile::getInfoName() const {
    return "info_best_replay";
}

extern "C" {
const char *bestlapIconPath __attribute__((aligned(8))) = "menu/icon/ICON_best.ico";
const char *licenseIconPath __attribute__((aligned(8))) = "menu/icon/ICON_license.ico";
}

const char **MemorycardBestlapReplayFile::iconModels() {
    unsigned index = m_metadata.category;
    return index - 9 <= 5 ? &licenseIconPath : &bestlapIconPath;
}

int MemorycardBestlapReplayFile::write(int port, void *data, int size, int format, GameProgress callback, void *arg) {
    char title[80], encoded[80], name[48];
    if ((unsigned)m_metadata.category - 9 < 6) {
// Japan uses fixed EUC-JP license/best-lap replay titles; export releases look them up in MemoryCardTranslations.
#if !GT3_LOCALIZED_TEXT
        strcpy(title, "\xa3\xc7\xa3\xd4\xa3\xb3\xa5\xe9\xa5\xa4\xa5\xbb\xa5\xf3\xa5\xb9\xa5\xea\xa5\xd7\xa5\xec\xa5\xa4\xa5\xc7\xa1\xbc\xa5\xbf");
#else
        strcpy(title, MemoryCardTranslations[12]);
#endif
    } else {
#if !GT3_LOCALIZED_TEXT
        strcpy(title, "\xa3\xc7\xa3\xd4\xa3\xb3\xa5\xd9\xa5\xb9\xa5\xc8\xa5\xe9\xa5\xc3\xa5\xd7\xa5\xea\xa5\xd7\xa5\xec\xa5\xa4\xa5\xc7\xa1\xbc\xa5\xbf");
#else
        strcpy(title, MemoryCardTranslations[13]);
#endif
    }
    strcat(title, ::cardTitleSeparator);
    strncpy(name, comment(), 16);
    name[16] = 0;
    encodeCardTitleSjis(encoded, reinterpret_cast<signed char *>(name));
    strcat(title, encoded);
    setTitle(title);
    return writeCardFile(port, data, size, 'B', format, callback, arg, 1);
}

long MemorycardBestlapReplayFile::computeId() const {
    int category = regulationCategoryIndex(m_metadata.replayKey);
    int car = regulationCarIndex(m_metadata.sharedKey);
    int id = (category << 12) | (m_metadata.variant << 26);
    id |= (m_metadata.category << 21) | car;
    return id;
}

void MemorycardBestlapReplayFile::filter(int type, long firstKey, long secondKey,
        int category, int variant) {
    if (((type == 'B' || type == 'R') &&
         (!firstKey || firstKey == m_metadata.replayKey) &&
         (!secondKey || secondKey == m_metadata.sharedKey) &&
         (!category || category == m_metadata.category) &&
         (!variant || variant == m_metadata.variant)) || !type)
        m_visible = 1;
    else
        m_visible = 0;
}

MemorycardSettingFile::MemorycardSettingFile() {}

MemorycardSettingFile::MemorycardSettingFile(const Entry &entry) : MemorycardGT3File(entry) {}

void buildSettingSearchPattern(char *dst) {
    buildMcSearchPattern(dst, 'S');
}

void MemorycardSettingFile::drawIcon(const IconDrawParams *event) {
    event->drawFlat(4);
}

const char *MemorycardSettingFile::getInfoName() const {
    return "info_setting";
}

extern "C" {
const char *settingIconPath __attribute__((aligned(8))) = "menu/icon/ICON_setting.ico";
}

const char **MemorycardSettingFile::iconModels() {
    return &settingIconPath;
}

long MemorycardSettingFile::computeId() const {
    int category = regulationCategoryIndex(m_metadata.sharedKey);
    int car = regulationCarIndex(m_metadata.settingsKey);
    int id = (category << 12) | (m_metadata.variant << 26);
    id |= (m_metadata.category << 21) | car;
    return id;
}

void MemorycardSettingFile::filter(int type, long firstKey, long secondKey,
        int category, int variant) {
    if ((type == 'S' &&
         (!firstKey || firstKey == m_metadata.sharedKey) &&
         (!secondKey || secondKey == m_metadata.settingsKey) &&
         (!category || category == m_metadata.category) &&
         (!variant || variant == m_metadata.variant)) || !type)
        m_visible = 1;
    else
        m_visible = 0;
}

int MemorycardSettingFile::write(int port, void *data, int size, int format, GameProgress callback, void *arg) {
    char title[80], encoded[80], name[48];
// Japan uses fixed EUC-JP setting title; export releases look it up in MemoryCardTranslations.
#if !GT3_LOCALIZED_TEXT
    strcpy(title, "\xa3\xc7\xa3\xd4\xa3\xb3\xa5\xbb\xa5\xc3\xa5\xc6\xa5\xa3\xa5\xf3\xa5\xb0\xa5\xc7\xa1\xbc\xa5\xbf");
#else
    strcpy(title, MemoryCardTranslations[14]);
#endif
    strcat(title, ::cardTitleSeparator);
    strncpy(name, comment(), 16);
    name[16] = 0;
    encodeCardTitleSjis(encoded, reinterpret_cast<signed char *>(name));
    strcat(title, encoded);
    setTitle(title);
    return writeCardFile(port, data, size, 'S', format, callback, arg, 1);
}

extern "C" void clearFileList(MemorycardFileList *);

MemorycardFileList::MemorycardFileList(unsigned count) {
    m_capacity = count;
    m_stride = 0;
    unsigned sizes[] = {sizeof(MemorycardPS1File), sizeof(MemorycardOtherPS2File),
                        sizeof(MemorycardReplayFile), sizeof(MemorycardGameFile),
                        sizeof(MemorycardSettingFile), sizeof(MemorycardDamageFile)};
    for (int i = 0; i < 6; ++i)
        if (m_stride < sizes[i])
            m_stride = sizes[i];
    m_stride = (m_stride + 15) & ~15;
    m_pool = static_cast<Block *>(pdistd::memalign(16, m_stride * count));
    resetPool();
    m_score = 0;
    m_context = 0;
}

MemorycardFileList::~MemorycardFileList() {
    clearFileList(this);
    pdistd::free(m_pool);
}

void MemorycardFileList::resetPool() {
    Block *block = m_free = m_pool;
    for (int i = 0; i < m_capacity - 1; ++i) {
        block->next = reinterpret_cast<Block *>(reinterpret_cast<char *>(block) + m_stride);
        block = block->next;
    }
    block->next = 0;
}

// Advance before handing out a file so the caller may recycle it.
class MemorycardFileIterator {
    MemorycardFile *m_next;
    MemorycardFileList *m_list;
public:
    MemorycardFileIterator(MemorycardFileList *list)
        : m_next(static_cast<MemorycardFile *>(list->m_head)), m_list(list) {}

    MemorycardFileIterator &operator++() {
        m_next = m_next ? static_cast<MemorycardFile *>(m_next->m_next) : 0;
        return *this;
    }

    MemorycardFile *next() {
        MemorycardFile *file = m_next;
        ++*this;
        return file;
    }
};

extern "C" void clearFileList(MemorycardFileList *list) {
    {
        MemorycardFileIterator it(list);
        while (MemorycardFile *file = it.next())
            file->clearIconLoaded();
    }
    setPageMode(2);
    MemorycardFileIterator it(list);
    while (MemorycardFile *file = it.next()) {
        file->releaseIcon(1);
        list->recycle(file);
    }
}

MemorycardFile *MemorycardFileList::findByIndex(int index) {
    MemorycardFileIterator it(this);
    while (MemorycardFile *file = it.next()) {
        if (file->m_entry.index == index)
            return file;
    }
    return 0;
}

MemorycardFile *MemorycardFileList::findByName(const char *name) {
    MemorycardFileIterator it(this);
    while (MemorycardFile *file = it.next()) {
        if (!strcmp(file->m_entry.name, name))
            return file;
    }
    return 0;
}

void MemorycardFileList::markStale() {
    MemorycardFileIterator it(this);
    while (MemorycardFile *file = it.next()) {
        markEntryStale(file->m_entry);
    }
}

void MemorycardFileList::removeStale() {
    MemorycardFileIterator it(this);
    while (MemorycardFile *file = it.next()) {
#if GT3_SAVED_GAME_RESUME
        if (file->m_entry.index <= -1024)
#else
        if (file->m_entry.index == -3)
#endif
            recycle(file);
    }
}

McFileNode *McFileLinkPool::popHead() {
    McFileNode *node = head;
    if (node == 0) {
        return 0;
    }
    head = node->next;
    return node;
}

bool MemorycardFileList::hasSpace() const {
    return m_free != 0;
}

void MemorycardFileList::recycle(MemorycardFile *file) {
    remove(file);
    file->~MemorycardFile();
    Block *block = reinterpret_cast<Block *>(file);
    block->next = m_free;
    m_free = block;
}

void MemorycardFileList::setScore(Score score, void *context) {
    m_score = score;
    m_context = context;
}

MemorycardFile *MemorycardFileList::highestScore() {
    MemorycardFileIterator it(this);
    MemorycardFile *best = 0;
    int bestScore = -1;
    while (MemorycardFile *file = it.next()) {
        int score = m_score(m_context, file);
        if (bestScore < score) {
            bestScore = score;
            best = file;
        }
    }
    return best;
}

MemorycardFile *MemorycardFileList::highestEligibleScore() {
    MemorycardFileIterator it(this);
    MemorycardFile *best = 0;
    int bestScore = -1;
    while (MemorycardFile *file = it.next()) {
        if (file->hasIcon()) {
            int score = m_score(m_context, file);
            if (bestScore < score) {
                bestScore = score;
                best = file;
            }
        }
    }
    return best;
}

MemorycardFile *MemorycardFileList::addEntry(MemorycardFile::Entry *entry) {
    McFileLinkPool *pool = reinterpret_cast<McFileLinkPool *>(this);
    char *node = reinterpret_cast<char *>(pool->popHead());
    if (!node) {
        MemorycardFile *old = highestScore();
        if (!old) return 0;
        recycle(old);
        node = reinterpret_cast<char *>(pool->popHead());
        if (!node) return 0;
    }
    MemorycardFile *file;
    if (*reinterpret_cast<unsigned short *>(entry->attributes + 24) & CARD_FILE_PS1) {
        file = new (node) MemorycardPS1File(*entry);
    } else if (matchesMcRegionDir(entry->name)) {
        switch (getMcEntryPrefix(entry->name)) {
        case 'G': file = new (node) MemorycardGameFile(*entry); break;
        case 'R': file = new (node) MemorycardReplayFile(*entry); break;
        case 'B': file = new (node) MemorycardBestlapReplayFile(*entry); break;
        case 'S': file = new (node) MemorycardSettingFile(*entry); break;
        default: file = new (node) MemorycardDamageFile(*entry); break;
        }
    } else {
        file = new (node) MemorycardOtherPS2File(*entry);
    }
    if (!file) return 0;
    pushBack(file);
    return file;
}

void MemorycardFileList::walkEntries() {
    MemorycardFileIterator it(this);
    while (it.next()) {}
}

bool MemorycardFileList::markDamaged(MemorycardFile *file) {
    MemorycardFile::Entry entry;
    entry = file->m_entry;
    if (!dynamic_cast<MemorycardDamageFile *>(file)) {
        recycle(file);
        McFileNode *node = reinterpret_cast<McFileLinkPool *>(this)->popHead();
        if (!node) return false;
        pushBack(new (node) MemorycardDamageFile(entry));
    }
    return true;
}

} // namespace gt2k_menu
