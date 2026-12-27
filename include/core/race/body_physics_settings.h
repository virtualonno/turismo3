#ifndef CORE_RACE_BODY_PHYSICS_SETTINGS_H
#define CORE_RACE_BODY_PHYSICS_SETTINGS_H

struct TrailColorKey {
    float r, g, b, a, remaining;
    void set(float red, float green, float blue, float alpha, float time) {
        r = red;
        g = green;
        b = blue;
        a = alpha;
        remaining = time;
    }
};

// Tuning of the sparks thrown up by a car body.
struct BodyPhysicsSettings {
    BodyPhysicsSettings();

    float drag, gravity, restitution, friction;
    float spread, minSpeed, maxSpeed, verticalSpread;
    float minRadius, maxRadius, density;
    float minLifetime, maxLifetime, bounceLifetime;
    TrailColorKey colors[4];
    float liftStart, liftEnd, liftChance, liftScale;
    float speedLimit;
    int minCount, maxCount;
    float distanceLimit;
    int flags;
};
extern BodyPhysicsSettings bodyPhysicsSettings;

#endif
