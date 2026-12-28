#ifndef CORE_RACE_RACE_COURSE_H
#define CORE_RACE_RACE_COURSE_H

typedef unsigned int CourseVector __attribute__((mode(TI)));
typedef unsigned long CourseId;

struct ModelGrid;
struct ModelGridTriangle;
struct ModelGridVertex;

struct CoursePosition {
    float x, y, z;
    int hint;
};

struct CourseContact : CoursePosition {
    float height;
    float scale[2];
    float plane[4];
    unsigned short indices[2];
    unsigned char missed, attribute, reserved, secondary;

    int surfaceType();
    int offTrack();
};

struct CourseQuery {
    float x, y, z, distance;
    float scale[2];
    int hint;
    unsigned short attribute, secondary;
    unsigned int indices[2];
    float plane[4];
    const ModelGridTriangle *triangle;
    const ModelGridVertex *vertices;
};

struct CourseMarker {
    unsigned short type, group;
    float distance;
};

struct CourseSection {
    unsigned int sectionFlags;
    ModelGridVertex *vertices;
    ModelGridTriangle *triangles;
    unsigned int sectionReserved;
    unsigned short *gates;
    unsigned short gateCount;
    unsigned short count;
    unsigned short links[20];

    void sampleScale(CourseQuery *query, const ModelGridTriangle *triangle, float length) const;
};

/* Ends of a wall on the ground plane. */
struct CourseWall {
    float startX, startZ, endX, endZ;
};

/* A line across the track, with its distance along the lap. */
struct CourseGate {
    float leftX, leftZ, rightX, rightZ;
    float distance;
    float normalX, normalZ, offset;
};

struct CoursePlacement {
    unsigned char data[32];
};

/* A light beside the road. Its kind selects a blended light of the scene; local is zero for
   a light without a place on the course. */
struct CourseLight {
    int kind;
    float direction[3];
    float position[3];
    float local;
};

typedef int (*CourseCallback)(void *, void *);
typedef void (*CourseSurfaceCallback)(const ModelGridTriangle *, const ModelGridVertex *, void *);
typedef void (*CourseWallCallback)(const CourseWall *, void *);

struct CourseInfo {
    unsigned int header[6];
    float length;
    float distance1c;
    unsigned char isClosedLoop, localLighting;
    unsigned short markerCount;
    CourseMarker *markers;
    unsigned int gridCount;
    CourseVector *grid;
    unsigned int sectionCount;
    CourseSection *sections;
    unsigned int wallCount;
    CourseWall *walls;
    unsigned int gateCount;
    CourseGate *gates;
    ModelGrid *surfaceGrid, *wallGrid;
    unsigned int placementCount;
    CoursePlacement *placements;
    int lightCount;
    CourseLight *lights;

    int project(CourseQuery *query);
    int intersect(CourseQuery *query);
    void sampleWheels(CourseContact *contacts);
    int traceA(CourseCallback callback, void *context, int hint,
               float minX, float minZ, float maxX, float maxZ);
    int traceB(CourseCallback callback, void *context, int hint,
               float minX, float minZ, float maxX, float maxZ);
    int countMarkers(int group);
    float markerDistance(int index, int group);
    int hasLink(int section, int link);
};

struct CameraKey {
    float position, value;
};

struct CameraCurve {
    int count;
    CameraKey keys[1];
    float evaluate(float position);
};

struct CourseCamera {
    unsigned int flags;
    float start, end;
    unsigned char framingHeader[0x30 - 0x0c];
    CameraCurve *curves[13];
    float weight;
    unsigned char cameraTail[0x80 - 0x68];
    void relocate(int delta);
};

struct CameraRange {
    float start, end;
    unsigned int flags;
    unsigned char rangeTail[0x14];
    int intersects(float from, float to, unsigned int mask);
};

struct CourseCameraTable {
    unsigned int magic;
    CourseCameraTable *base;
    unsigned int header[4];
    float lapLength, totalLength;
    unsigned int tableReserved;
    int count;
    CourseCamera *entries;
    int secondaryCount;
    CourseCamera *secondary;
    unsigned int rangeCount;
    CameraRange *ranges;

    void relocate();
    float period();
    int span();
    float wrap(float position);
    int find(float position);
    int collect(float position, CourseCamera **out, int capacity);
    CameraRange *rangeAt(float position);
    int intersects(float from, float to, unsigned int mask);
};

struct ModelResource;
struct ModelGridSearch;
struct ModelPassHeader;
struct FlareResource;
struct TransformTrackSet;
struct SceneLightBlock;
struct BodyTable;
class CourseMap;

struct CourseData;
extern "C" void shutdownCourseData(CourseData *data);

struct CourseData {
    CourseData *base;
    ModelResource *mainModel;
    ModelGridSearch *mainGrids[3];
    ModelResource *skyModel;
    ModelGridSearch *skyGrid;
    ModelGridSearch *extraGrid;
    unsigned int gridTail;
    ModelResource *shadowModel;
    ModelGridSearch *shadowGrid;
    unsigned int shadowTail[2];
    ModelResource *reflectModel;
    ModelGridSearch *reflectGrid;
    unsigned int reflectTail[6];
    ModelResource *envModel;
    ModelResource *extraModel;
    ModelResource *sideModels[2];
    void *textureTable;
    void *texture;
    ModelResource *overlayModel;
    CourseInfo *info;
    FlareResource *flares;
    ModelPassHeader *billboards;
    void *lights;
    SceneLightBlock *extension;
    CourseMap *map;
    CourseCameraTable *cameras;
    TransformTrackSet *tracks;
    BodyTable *bodies;
    void *tables[4];

    static CourseData *read(CourseId id, void *memory);
    void initialize();
    void shutdown() { shutdownCourseData(this); }
};

class CoursePlacementManager {
public:
    int add(CoursePlacement *placement);
};

struct ParticleRenderer;
struct WheelContact;
void emitDebris(ParticleRenderer *renderer, WheelContact *contact);

class CourseEffectManager {
public:
    void update(void *context) {
        emitDebris(reinterpret_cast<ParticleRenderer *>(this), static_cast<WheelContact *>(context));
    }
};

class _UnitArenaBase;

class RaceCourse {
    friend class DynamicsConductor;
    friend class RaceOrganization;
    friend struct ConsoleRace;
    friend struct EngineVoices;
    friend struct ShotBank;
    CourseData *data;
    void *particles;
    CoursePlacementManager *placementManager;
    CourseEffectManager *effects;
    // GNU v2 appends the first virtual table pointer here, at 0x10.
public:
    // The attach and start cameras are the same for every course and are loaded once.
    static CourseCameraTable *attachTable;
    static CourseCameraTable *startTable;

    static void allocateArena();
    static void freeArena();
    static void *acquire();
    static void release(void *block);
    static void loadCameras();
    static void freeCameras();
    static void *operator new(unsigned int size);
    static void operator delete(void *ptr, unsigned int size);
    RaceCourse();
    virtual ~RaceCourse();
    void unload();
    void load(CourseId id);
    void load(const char *name);
    CourseVector gridPosition(int index);
    float length();
    float project(CoursePosition *position);
    void sample(CourseContact *contact);
    void sampleWheels(CourseContact *contacts);
    void normal(float x, float y, float z, int hint, float *plane);
    void normal(const float *position, int *hint, float *plane);
    void normal(const float *position, int *hint, int *attribute, float *plane);
    int traceA(CourseCallback callback, void *context, int hint, float x, float z, float dx, float dz);
    int traceB(CourseCallback callback, void *context, int hint, float x, float z, float dx, float dz);
    int collectCameras(CourseCamera **out, int capacity, float position);
    int cameraSpan();
    void addPlacements();
    void updateEffects(void *context);
    static void *detachArena();
    static void *attachArena(void *memory, unsigned int size);
    static CourseCamera *attachCamera(int index);
    static int attachCameraCount();
    static CourseCameraTable *attachCameras();
    static CourseCamera *startCamera(int index);
    static int startCameraCount();
    static CourseCameraTable *startCameras();
    static _UnitArenaBase *arena();
    int hasLink(int section, int link);
    float distance1c();
    float markerDistance(int index, int group);
    int countMarkers(int group);
    CourseData *courseData();
};

#endif
