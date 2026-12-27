#include "core/race/dynamics_conductor.h"
#include "core/race/orientation.h"

static float headingStiffness[2] = { 30.0f, 100.0f };
static float headingDamping[2] = { 10.0f, 20.0f };

void CarStateSub::resetFilters() {
    headingFilter.position = angles[headingAxis];
    pitchFilter.position = angles[pitchAxis];
    headingFilter.acceleration = 0.0f;
    headingFilter.velocity = 0.0f;
    headingOffset = 0.0f;
    pitchFilter.velocity = 0.0f;
    pitchOffset = 0.0f;
}

// Eases the drawn heading and pitch toward the simulated ones.
void updateHeadingDelta(CarStateSub *state) {
    const float step = 1.0f / raceFramesPerSecond;
    float stiffness = headingStiffness[0];
    float damping = headingDamping[0];
    float acceleration = angleDifference(state->angles[headingAxis], state->headingFilter.position) * stiffness
                         - state->headingFilter.velocity * damping;
    state->headingFilter.velocity += (state->headingFilter.acceleration + acceleration) * 0.5f * step;
    state->headingFilter.acceleration = acceleration;
    state->headingFilter.position += state->headingFilter.velocity * step;
    float pitchStiffness = 20.0f;
    float pitchDamping = 10.0f;
    state->headingFilter.position = wrapAngle(state->headingFilter.position);
    state->headingOffset = angleDifference(state->angles[headingAxis], state->headingFilter.position);
    acceleration = angleDifference(state->angles[pitchAxis], state->pitchFilter.position) * pitchStiffness
                   - state->pitchFilter.velocity * pitchDamping;
    state->pitchFilter.velocity += acceleration * step;
    state->pitchFilter.position += state->pitchFilter.velocity * step;
    state->pitchFilter.position = wrapAngle(state->pitchFilter.position);
    state->pitchOffset = angleDifference(state->angles[pitchAxis], state->pitchFilter.position);
}
