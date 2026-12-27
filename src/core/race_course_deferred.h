#ifndef CORE_RACE_COURSE_DEFERRED_H
#define CORE_RACE_COURSE_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

struct CourseBindings {
    CourseData *data;
    ParticlePool *particles;
    CoursePlacementManager *placements;
    CourseEffectManager *effects;
};

static inline CourseBindings &courseBindings(unsigned int course) {
    return *reinterpret_cast<CourseBindings *>(course);
}

extern UnitArena<64> courseArena;
extern "C" int hasCollisionPair(void *table, int section, int link);

struct RaceCourseDeferred {
    static CourseInfo *raceCourseStateField112(unsigned int course) __asm__("raceCourseStateField112__FUi");
    static CourseCameraTable *raceCourseStateField136(unsigned int course) __asm__("raceCourseStateField136__FUi");
    static void *courseDataWord124(unsigned int course) __asm__("courseDataWord124__FUi");
    static void *courseDataWord148At(unsigned int course, unsigned int index) __asm__("courseDataWord148At__FUiUi");
    static SceneLightBlock *courseDataWord128(unsigned int course) __asm__("courseDataWord128__FUi");
    static void setCoursePlacementWord4(unsigned int course, unsigned int particles)
        __asm__("setCoursePlacementWord4__FUiUi");
    static ParticlePool *coursePlacementWord4(unsigned int course) __asm__("coursePlacementWord4__FUi");
    static void setCoursePlacementWord12(unsigned int course, unsigned int effects)
        __asm__("setCoursePlacementWord12__FUiUi");
    static CourseEffectManager *coursePlacementWord12(unsigned int course) __asm__("coursePlacementWord12__FUi");
    static void setCoursePlacementManager(unsigned int course, unsigned int manager)
        __asm__("setCoursePlacementManager__FUiUi");
    static CoursePlacementManager *coursePlacementManager(unsigned int course) __asm__("coursePlacementManager__FUi");
    static BodyTable *courseDataWord144(unsigned int course) __asm__("courseDataWord144__FUi");
};

inline CourseInfo *RaceCourseDeferred::raceCourseStateField112(unsigned int course) {
    return courseBindings(course).data->info;
}

inline CourseCameraTable *RaceCourseDeferred::raceCourseStateField136(unsigned int course) {
    return courseBindings(course).data->cameras;
}

inline CourseData *RaceCourse::courseData() {
    return data;
}

inline void *RaceCourseDeferred::courseDataWord124(unsigned int course) {
    return courseBindings(course).data->lights;
}

inline void *RaceCourseDeferred::courseDataWord148At(unsigned int course, unsigned int index) {
    return courseBindings(course).data->tables[index];
}

inline SceneLightBlock *RaceCourseDeferred::courseDataWord128(unsigned int course) {
    return courseBindings(course).data->extension;
}

inline void RaceCourseDeferred::setCoursePlacementWord4(unsigned int course, unsigned int particles) {
    courseBindings(course).particles = reinterpret_cast<ParticlePool *>(particles);
}

inline ParticlePool *RaceCourseDeferred::coursePlacementWord4(unsigned int course) {
    return courseBindings(course).particles;
}

inline void RaceCourseDeferred::setCoursePlacementWord12(unsigned int course, unsigned int effects) {
    courseBindings(course).effects = reinterpret_cast<CourseEffectManager *>(effects);
}

inline CourseEffectManager *RaceCourseDeferred::coursePlacementWord12(unsigned int course) {
    return courseBindings(course).effects;
}

inline void RaceCourseDeferred::setCoursePlacementManager(unsigned int course, unsigned int manager) {
    courseBindings(course).placements = reinterpret_cast<CoursePlacementManager *>(manager);
}

inline CoursePlacementManager *RaceCourseDeferred::coursePlacementManager(unsigned int course) {
    return courseBindings(course).placements;
}

inline BodyTable *RaceCourseDeferred::courseDataWord144(unsigned int course) {
    return courseBindings(course).data->bodies;
}

inline int RaceCourse::countMarkers(int group) {
    return data->info->countMarkers(group);
}

inline float RaceCourse::markerDistance(int index, int group) {
    return data->info->markerDistance(index, group);
}

inline float RaceCourse::distance1c() {
    return data->info->distance1c;
}

inline int RaceCourse::hasLink(int section, int link) {
    return hasCollisionPair(data->info, section, link);
}

inline _UnitArenaBase *RaceCourse::arena() {
    return &courseArena;
}

inline CourseCameraTable *RaceCourse::startCameras() {
    return startTable;
}

inline int RaceCourse::startCameraCount() {
    return startTable->count;
}

inline CourseCamera *RaceCourse::startCamera(int index) {
    return &startTable->entries[index];
}

inline CourseCameraTable *RaceCourse::attachCameras() {
    return attachTable;
}

inline int RaceCourse::attachCameraCount() {
    return attachTable->count;
}

inline CourseCamera *RaceCourse::attachCamera(int index) {
    return &attachTable->entries[index];
}

inline void *RaceCourse::attachArena(void *memory, unsigned int size) {
    return courseArena.reset(memory, size, 0xd00000);
}

inline void *RaceCourse::detachArena() {
    return courseArena.clear();
}

#endif
