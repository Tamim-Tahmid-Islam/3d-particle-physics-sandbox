#pragma once

#include "Vec3.h"

/// Available runtime-switchable particle emitter presets.
enum class EmitterMode {
    Fountain = 0,
    RadialBurst = 1,
    Vortex = 2
};

/// Single particle record stored in a pre-allocated fixed-capacity pool.
struct Particle {
    Vec3 position{0.0f, 0.0f, 0.0f};
    Vec3 velocity{0.0f, 0.0f, 0.0f};
    Vec3 acceleration{0.0f, 0.0f, 0.0f};
    Vec3 color{1.0f, 1.0f, 1.0f};
    float alpha = 1.0f;
    float size = 0.12f;
    float age = 0.0f;
    float lifetime = 1.0f;
    bool active = false;
};
