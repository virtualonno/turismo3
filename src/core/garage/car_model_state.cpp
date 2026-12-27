#define CAR_MODEL_STATE_CALLBACK_MEMBER
#include "core/garage/car_model_state.h"
#include "core/garage/car_profile_entry.h"
#include "core/garage/parameter_database.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/model_tint.h"
#include "core/graphics/pgl_matrix.h"
#include "core/system/database_io.h"
#include "core/system/pdistd_heap.h"
#include <stdlib.h>
#include <string.h>

int carProfileCount = 0;
CarProfileEntry *carProfiles = 0;
static int carModelStateReserved = 0;
static float projectedDirection[4] __attribute__((aligned(16)));
static ModelTint carModelTint;
float carLightLevel = 0.0f;

int getTexSlotValue(TexSlot *slot);

extern "C" {
void setModelFactor(int factor, float value);
void pgluEnable(int mode);
void pgluDisable(int mode);
void pgluSetFactor(int target, float value);
void pglMatrixMode(int mode);
void pglPushMatrix();
void pglPopMatrix();
void translateModel(float, float, float);
void adjustModelProjection(float offset);
void pglSetTint(float red, float green, float blue, float alpha);
void pglSetPlane(float x, float y, float z, float w);
}

int compareEntryKeys(const void *left, const void *right) {
    unsigned long a = *(const unsigned long *)left;
    unsigned long b = *(const unsigned long *)right;
    if (a < b)
        return -1;
    return a > b;
}

struct ProfileDirectory {
    const char **archive;
    unsigned offset;

    ProfileDirectory(const ProfileDirectory &ref) : archive(ref.archive), offset(ref.offset) {}
    ProfileDirectory(const char **arc, unsigned pos) : archive(arc), offset(pos) {}

    // Skip the directory header and its first (non-car) entry.
    ProfileDirectory child(int index) const {
        return ProfileDirectory(archive, ((const unsigned *)(offset + 4 * index + (unsigned)*archive))[3]);
    }

    int count() const { return ((const int *)(offset + (unsigned)*archive))[1]; }
    const char *name() const {
        unsigned nameOffset = *(const unsigned *)(*archive + offset) & 0x00ffffff;
        return *archive + nameOffset;
    }
};

struct RofsMount;
ProfileDirectory lookupRofsPath(RofsMount *, const char *);

static inline ProfileDirectory profileFolder(DatabaseIoContext *io, const char *name) {
    return lookupRofsPath((RofsMount *)&io->options, name);
}

void indexCarProfiles() {
    ProfileDirectory dir = profileFolder(&databaseIoContext, "cars/day");
    if (0) {
        profileFolder(&databaseIoContext, "cars/.list");
    }
    carProfileCount = dir.count() - 1;
    carProfiles = (CarProfileEntry *)pdistd::realloc(carProfiles, carProfileCount * sizeof(CarProfileEntry));
    for (int i = 0; i < carProfileCount; ++i) {
        ProfileDirectory entry = dir.child(i);
        CarProfileEntry *profile = &carProfiles[i];
        profile->name = entry.name();
        profile->key = carDatabaseKey(profile->name);
    }
    qsort(carProfiles, carProfileCount, sizeof(CarProfileEntry), compareEntryKeys);
}

int findCarProfile(unsigned long key) {
    int lo = 0, hi = carProfileCount;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        CarProfileEntry *entry = carProfiles + mid;
        if (key == entry->key)
            return mid;
        if (key < entry->key)
            hi = mid;
        else
            lo = mid + 1;
    }
    return 0;
}

const char *carProfileName(unsigned long key) {
    return carProfiles[findCarProfile(key)].name;
}

char *buildEntryProfile(unsigned long key, char *path, int variant) {
    const char *folder = "cars/day/";
    switch (variant) {
    case 3: folder = "cars/eve/"; break;
    case 1: folder = "cars/night/"; break;
    case 2: folder = "menu/cars/"; break;
    }
    strcpy(path, folder);
    strcat(path, carProfileName(key));
    return path;
}

int loadEntryProfile(unsigned long key, void *memory, int menu) {
    char path[64];
    buildEntryProfile(key, path, menu ? 2 : 0);
    return (int)readDatabaseFile(path, memory, 0xa8000, 1, &databaseIoContext);
}

inline void raise(int &limit, int value) {
    if (limit < value)
        limit = value;
}

void setCarModelResource(CarModelState *state, ModelResource *model, int relocate) {
    state->model = model;
    if (relocate)
        state->model->fixup();
    if (state->model == state->model->base && state->model->textures && state->model->textures[0]) {
        int limit = 0;
        for (int i = 0; i < state->model->textureCount; ++i) {
            raise(limit, getTexSlotValue(state->model->textures[i]));
        }
        state->slotLimit = limit;
    }
}

void clearCarModelState(unsigned int state) {
    ((CarModelState *)state)->model = 0;
}

CarModelState::CarModelState() {
    model = 0;
    variant = 0;
    slotLimit = 0;
    history.fill(0);
}

CarModelState::~CarModelState() {}

CarModel::Callback::Callback() {
    forcedLevel = -1;
    threshold = 220.0f;
    flag = 0;
    int *p = (int *)weights + 3;
    for (int i = 3; i >= 0; --i)
        *p-- = 0;
    scale = 0.5f;
}

CarModel::Callback::~Callback() {}

int CarModel::Callback::select(int index) {
    switch (index) {
    case 0: return flag;
    case 1: case 2: case 3: case 4:
        ModelSet::setShapePosition(weights[index - 1]);
        break;
    case 5: ModelSet::setShapePosition(scale); break;
    }
    return 0;
}

int CarModel::Callback::chooseLevel(float size) {
    if (forcedLevel >= 0)
        return forcedLevel;
    if (size > threshold)
        return 0;
    if (size > threshold * 0.33f)
        return 1;
    return 2;
}

void ModelFlagHistory::fill(int flag) {
    signed char *p = samples + 3;
    for (int i = 3; i >= 0; --i)
        *p-- = flag;
}

void ModelFlagHistory::push(int flag) {
    for (int i = 0; i < 3; ++i)
        samples[i] = samples[i + 1];
    samples[3] = flag;
}

float ModelFlagHistory::fraction() const {
    float count = 0.0f;
    for (int i = 0; i < 4; ++i)
        if (samples[i])
            count += 1.0f;
    return count * 0.25f;
}

void CarModelState::setFlag(int value) {
    callback.flag = value;
    history.push(value);
}

void CarModelState::resetFlag(int value) {
    callback.flag = value;
    history.fill(value);
}

void CarModelState::setWeight(unsigned index, float value) {
    if (index < 4)
        callback.weights[index] = value;
}

void setCarModelScale(unsigned int state, float scale) {
    ((CarModelState *)state)->callback.scale = scale;
}

void setCarModelFloat48(unsigned int state, float fade) {
    ((CarModelState *)state)->fade = fade;
}

extern "C" {
void applyModelFade(CarModelState *state) {
    setModelFactor(0, 1.0f - state->fade);
}

void resetModelFade() {
    setModelFactor(0, 1.0f);
}
}

void CarModelState::draw() {
    ModelResource *resource = model;
    if (resource) {
        int limit = slotLimit;
        int slot = variant;
        if (slot >= limit) {
            if (limit == 0) slot = 0;
            else slot %= limit;
        }
        selectTextureVariant(resource, slot);
        ModelSet::selectVariant((ModelSet::Model *)resource, slot);
        ModelSet::setRenderMode((int)this);
        pgluEnable(4097);
        pgluSetFactor(2, 1.0f);
        pgluSetFactor(4, 1.0f);
        pgluSetFactor(3, history.fraction());
        model->draw(0);
        pgluDisable(4097);
        ModelSet::setRenderMode(0);
    }
}

extern "C" void coreEmptyHookNine(void) {}

void CarModelState::drawDetail() {
    if (model) {
        ModelSet::setRenderMode((int)this);
        model->draw(7);
        ModelSet::setRenderMode(0);
    }
}

void CarModelState::drawModel() {
    if (model) {
        ModelSet::setRenderMode((int)this);
        model->draw(4);
        ModelSet::setRenderMode(0);
    }
}

extern "C" void projectModelDirection(float x, float y, float z) {
    float direction[4];
    direction[0] = x;
    direction[2] = z;
    direction[1] = 0.0f;
    direction[3] = 0.0f;
    projectParticle(projectedDirection, direction);
}

void setCarModelTint(float r, float g, float b, float a) {
    carModelTint.red = r;
    carModelTint.green = g;
    carModelTint.blue = b;
    carModelTint.alpha = a;
}

void CarModelState::beginPass() {
    ModelSet::setRenderMode((int)this);
    pglMatrixMode(1);
    pglPushMatrix();
    adjustModelProjection(0.005f);
    pglMatrixMode(0);
    pglPushMatrix();
    translateModel(0.0f, 0.02f, 0.0f);
}

void CarModelState::endPass() {
    pglMatrixMode(1);
    pglPopMatrix();
    pglMatrixMode(0);
    pglPopMatrix();
    ModelSet::setRenderMode(0);
}

void drawCarShadow(CarModelState *state) {
    if (state->model) {
        float direction[4];
        pglPushMatrix();
        pglInvertRigidMatrix();
        projectParticle(direction, projectedDirection);
        pglPopMatrix();

        float projection[16];
        projection[0] = 1.0f;
        projection[4] = direction[0];
        projection[8] = 0.0f;
        projection[12] = 0.0f;
        projection[1] = 0.0f;
        projection[5] = 0.0f;
        projection[9] = 0.0f;
        projection[13] = 0.0f;
        projection[2] = 0.0f;
        projection[6] = direction[2];
        projection[10] = 1.0f;
        projection[14] = 0.0f;
        projection[3] = 0.0f;
        projection[7] = 0.0f;
        projection[11] = 0.0f;
        projection[15] = 1.0f;
        state->beginPass();
        pglMultiplyMatrix(projection);
        pglSetTint(carModelTint.red, carModelTint.green, carModelTint.blue, 0.0f);
        pglSetPlane(1.0f, 1.0f, 1.0f, carLightLevel * carModelTint.alpha);
        state->model->draw(1);
        state->endPass();
    }
}

namespace gt2k_menu {
void prepareCarPreviewB(void *data) {
    CarModelState *state = (CarModelState *)data;
    if (state->model) {
        state->beginPass();
        pglSetTint(carModelTint.red, carModelTint.green, carModelTint.blue, 0.0f);
        pglSetPlane(1.0f, 1.0f, 1.0f, carModelTint.alpha);
        state->model->draw(6);
        state->endPass();
    }
}
}

void CarModelState::drawPass() {
    if (model) {
        beginPass();
        model->draw(5);
        endPass();
    }
}

namespace gt2k_menu {
void prepareCarPreviewA(void *data) {
    CarModelState *state = (CarModelState *)data;
    if (state->model) {
        ModelSet::setRenderMode((int)state);
        pglSetTint(0.0f, 0.0f, 0.0f, 0.0f);
        pglSetPlane(1.0f, 1.0f, 1.0f, 1.0f);
        state->model->draw(6);
        ModelSet::setRenderMode(0);
    }
}
}
