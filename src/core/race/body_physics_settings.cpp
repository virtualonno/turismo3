#include "core/race/body_physics_settings.h"

BodyPhysicsSettings bodyPhysicsSettings;

BodyPhysicsSettings::BodyPhysicsSettings() {
    drag = 0.349999f;
    gravity = 9.81f;
    restitution = 0.499998f;
    friction = 0.499998f;
    spread = 10.0f;
    minSpeed = 0.299998f;
    maxSpeed = 0.699998f;
    verticalSpread = 0.199999f;
    minRadius = 0.009998f;
    maxRadius = 0.029998f;
    density = 500.0f;
    minLifetime = 0.599999f;
    maxLifetime = 1.999997f;
    bounceLifetime = 0.599999f;
    liftStart = 0.089998f;
    liftEnd = 0.109999f;
    liftChance = 0.899999f;
    liftScale = 0.024999f;
    speedLimit = 100.0f;
    minCount = 5;
    maxCount = 20;
    distanceLimit = 200.0f;
    flags = 0;
    colors[0].set(1.0f, 0.599999f, 0.199999f, 1.0f, 0.8f);
    colors[1].set(0.999998f, 0.499998f, 0.0f, 1.0f, 0.399998f);
    colors[2].set(0.799998f, 0.0f, 0.0f, 1.0f, 0.149998f);
    colors[3].set(0.199999f, 0.0f, 0.0f, 1.0f, 0.0f);
}
