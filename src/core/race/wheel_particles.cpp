#include "core/race/dynamics_conductor.h"
#include "core/race/particle_pool.h"
#include "core/system/unit_arena_64.h"
#include <new>

void emitCourseParticleIfActive(unsigned int course, unsigned int emitter);

// What each wheel throws up, with the motion that decides how much.
struct WheelParticleEmitter : ParticleEmitter {
    float slip;
    float longitudinalSpeed;
    float rollingSpeed;
};

inline void emitParticles(RaceCourse *course, const WheelParticleEmitter *emitter) {
    emitCourseParticleIfActive((unsigned)course, (unsigned)emitter);
}

extern "C" void emptyCarStepHook(void) {
}

void updateCoursePosition(CarPhysics *car) {
    CarStateSub *state = &car->state;
    for (int i = 0; i < 4; ++i) {
        WheelParticleEmitter emitter;
        WheelState *wheel = &state->wheels[i];
        emitter.flags = i;
        emitter.type = wheel->surface;
        emitter.shade = car->contacts[i].scale[0];
        emitter.intensity = wheel->surfaceWear;
        emitter.f_14 = state->angles[headingAxis] + wheel->steer;
        emitter.position[0] = state->position[0] + wheel->offset[0];
        emitter.position[1] = wheel->roadHeight;
        emitter.position[2] = -(state->position[1] + wheel->offset[1]);
        for (int j = 0; j < 4; ++j) {
            emitter.ground[j] = car->contacts[i].plane[j];
        }
        emitter.ground[3] -= emitter.ground[1] * 0.05f;
        emitter.slip = wheel->slipInput;
        emitter.longitudinalSpeed = wheel->longitudinalSpeed;
        emitter.rollingSpeed = wheel->rollingSpeed;
        emitParticles(car->course, &emitter);
    }
}
