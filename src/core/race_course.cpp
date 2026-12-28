#ifdef __GNUG__
#pragma implementation "race_course_deferred.h"
#endif
#include <new>
#include "core/system/unit_arena.h"
extern UnitArena<64> courseArena;
#include "core/race/race_course.h"
#include "core/race/particle_pool.h"
#include "race_course_deferred.h"
#include "gt3/edition.h"

#include "core/system/database_io.h"
#include "core/system/pdistd_heap.h"
#include "race/race_allocation.h"

extern "C" CourseId carDatabaseKey(const char *name);
struct BodyLists;
struct BodyPlacement;
int addBody(BodyLists *list, const BodyPlacement *placement);
CourseData *readCourseFile(unsigned long long key, void *memory);

static const unsigned int courseBytes = 0xd00000;
static const unsigned int cameraBytes = 0x4000;
CourseCameraTable *RaceCourse::startTable;
CourseCameraTable *RaceCourse::attachTable;

void RaceCourse::allocateArena() {
    void *memory = pdistd::malloc(courseBytes + 128);
    courseArena.reset(memory, courseBytes + 128, courseBytes);
}

UnitArena<64> courseArena;

void RaceCourse::freeArena() {
    pdistd::free(courseArena.clear());
}

void *RaceCourse::acquire() {
    return courseArena.alloc(0);
}

void RaceCourse::release(void *block) {
    courseArena.free(block);
}

void RaceCourse::loadCameras() {
    if (!startTable) {
        void *buffer = pdistd::memalign(64, cameraBytes);
        startTable = (CourseCameraTable *)readDatabaseFile("cameras/start.cam", buffer, cameraBytes, 1, &databaseIoContext);
        startTable->relocate();
    }
    if (!attachTable) {
        void *buffer = pdistd::memalign(64, cameraBytes);
        attachTable = (CourseCameraTable *)readDatabaseFile("cameras/attach.cam", buffer, cameraBytes, 1, &databaseIoContext);
        attachTable->relocate();
    }
}

void RaceCourse::freeCameras() {
    if (startTable) {
        pdistd::free(startTable);
        startTable = 0;
    }
    if (attachTable) {
        pdistd::free(attachTable);
        attachTable = 0;
    }
}

DEFINE_RACE_ALLOCATION(RaceCourse)

RaceCourse::RaceCourse() : data(0), particles(0), placementManager(0), effects(0) {}

RaceCourse::~RaceCourse() {
    unload();
}

extern "C" void updateCourseNoop(void) {
}

void RaceCourse::unload() {
    if (data) {
        // JP frees the course without shutting it down.
#if GT3_EXTENDED_PHYSICS
        data->shutdown();
#endif
        courseArena.free(data);
    }
    data = 0;
}

void RaceCourse::load(CourseId id) {
    if (!data) {
        data = readCourseFile(id, courseArena.alloc(0));
        data->initialize();
    }
}

void RaceCourse::load(const char *name) {
    load(carDatabaseKey(name));
}

float courseStartSlotOppositeHeading(unsigned int course, unsigned int slot) {
    const CourseVector *grid = courseBindings(course).data->info->grid;
    return reinterpret_cast<const float *>(&grid[slot])[3] + 3.1415927f;
}

CourseVector RaceCourse::gridPosition(int index) {
    return data->info->grid[index];
}

float RaceCourse::length() {
    return data->info->length;
}

float RaceCourse::project(CoursePosition *position) {
    CourseQuery query;
    query.x = position->x;
    query.y = position->y;
    query.z = position->z;
    query.hint = position->hint;
    query.distance = 0.0f;
    data->info->project(&query);
    position->hint = query.hint;
    return query.distance;
}

void RaceCourse::sample(CourseContact *contact) {
    CourseQuery query;
    query.x = contact->x;
    query.y = contact->y;
    query.z = contact->z;
    query.scale[0] = 1.0f;
    query.scale[1] = 1.0f;
    query.hint = contact->hint;
    query.attribute = 0;
    query.secondary = 0;
    contact->missed = !data->info->intersect(&query);
    contact->hint = query.hint;
    contact->height = query.y;
    contact->attribute = query.attribute;
    contact->secondary = query.secondary;
    contact->scale[0] = query.scale[0];
    contact->scale[1] = query.scale[1];
    contact->indices[0] = query.indices[0];
    contact->indices[1] = query.indices[1];
    contact->plane[0] = query.plane[0];
    contact->plane[1] = query.plane[1];
    contact->plane[2] = query.plane[2];
    contact->reserved = 0;
    contact->plane[3] = query.plane[3];
}

void RaceCourse::sampleWheels(CourseContact *contacts) {
    data->info->sampleWheels(contacts);
}

void RaceCourse::normal(float x, float y, float z, int hint, float *plane) {
    CourseQuery query;
    query.x = x;
    query.y = y;
    query.z = z;
    query.hint = hint;
    if (data->info->intersect(&query)) {
        plane[0] = query.plane[0];
        plane[1] = query.plane[1];
        plane[2] = query.plane[2];
        plane[3] = query.plane[3];
    } else {
        plane[0] = 0.0f;
        plane[1] = 1.0f;
        plane[2] = 0.0f;
        plane[3] = 0.0f;
    }
}

void RaceCourse::normal(const float *position, int *hint, float *plane) {
    int attribute;
    normal(position, hint, &attribute, plane);
}

void RaceCourse::normal(const float *position, int *hint, int *attribute, float *plane) {
    CourseQuery query;
    query.x = position[0];
    query.y = position[1];
    query.z = position[2];
    query.hint = *hint;
    if (data->info->intersect(&query)) {
        *hint = query.hint;
        plane[0] = query.plane[0];
        plane[1] = query.plane[1];
        plane[2] = query.plane[2];
        plane[3] = query.plane[3];
        *attribute = query.attribute;
    } else {
        plane[0] = 0.0f;
        plane[1] = 1.0f;
        plane[2] = 0.0f;
        plane[3] = 0.0f;
        *hint = -1;
        *attribute = 0;
    }
}

int RaceCourse::traceA(CourseCallback callback, void *context, int hint, float x, float z, float dx, float dz) {
    return data->info->traceA(callback, context, hint, x, z, dx, dz);
}

int RaceCourse::traceB(CourseCallback callback, void *context, int hint, float x, float z, float dx, float dz) {
    return data->info->traceB(callback, context, hint, x, z, dx, dz);
}

int RaceCourse::collectCameras(CourseCamera **out, int capacity, float position) {
    return data->cameras->collect(position, out, capacity);
}

int RaceCourse::cameraSpan() {
    return data->cameras->span();
}

void RaceCourse::addPlacements() {
    if (data->bodies) {
        CoursePlacementManager *manager = placementManager;
        CourseInfo *info = data->info;
        if (manager) {
            for (unsigned int i = 0; i < info->placementCount; ++i) {
                addBody(reinterpret_cast<BodyLists *>(manager),
                        reinterpret_cast<const BodyPlacement *>(&info->placements[i]));
            }
        }
    }
}

void emitCourseParticleIfActive(unsigned int course, unsigned int emitter) {
    ParticlePool *pool = courseBindings(course).particles;
    if (pool) {
        pool->emit(reinterpret_cast<const ParticleEmitter *>(emitter));
    }
}

void RaceCourse::updateEffects(void *context) {
    if (effects) {
        effects->update(context);
    }
}

template<unsigned int Alignment>
void UnitArena<Alignment>::initPool() {
    unsigned int block = ((int)m_buffer + (int)(Alignment - 1)) & ~(int)(Alignment - 1);
    unsigned int stride = (m_capacity + (int)(Alignment - 1)) & ~(int)(Alignment - 1);
    unsigned int end = (int)m_buffer + m_unitSize;
    unsigned int head = 0;
    m_usedCount = 0;
    m_freeCount = 0;
    for (unsigned int next = block + stride; next <= end; next += stride) {
        *(void **)block = (void *)head;
        head = block;
        block = next;
        ++m_freeCount;
    }
    m_freeHead = (void *)head;
}
