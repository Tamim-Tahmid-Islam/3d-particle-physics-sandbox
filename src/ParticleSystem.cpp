#include "ParticleSystem.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 2.0f * kPi;

constexpr float kFountainRate = 1050.0f;    // particles / sec
constexpr float kVortexRate = 950.0f;       // particles / sec
constexpr float kBurstInterval = 1.35f;     // seconds between explosions
constexpr std::size_t kBurstBatchSize = 950;
} // namespace

ParticleSystem::ParticleSystem()
    : m_particles(kMaxParticles), m_rng(0x5F3759DFu) {
    reset();
}

void ParticleSystem::reset() {
    for (Particle& p : m_particles) {
        p.active = false;
    }
    m_searchCursor = 0;
    m_activeCount = 0;
    m_emitAccumulator = 0.0f;
    m_burstTimer = 0.0f;

    if (m_emitterMode == EmitterMode::RadialBurst) {
        spawnRadialBurstBatch(kBurstBatchSize);
    }
}

void ParticleSystem::setEmitterMode(EmitterMode mode) {
    if (m_emitterMode == mode) {
        return;
    }
    m_emitterMode = mode;
    m_emitAccumulator = 0.0f;
    m_burstTimer = 0.0f;

    if (m_emitterMode == EmitterMode::RadialBurst) {
        spawnRadialBurstBatch(kBurstBatchSize);
    }
}

Vec3 ParticleSystem::getEmitterOrigin() const {
    switch (m_emitterMode) {
        case EmitterMode::Fountain:
            return Vec3(0.0f, 0.20f, 0.0f);
        case EmitterMode::RadialBurst:
            return Vec3(0.0f, 4.10f, 0.0f);
        case EmitterMode::Vortex:
            return Vec3(0.0f, 0.25f, 0.0f);
    }
    return Vec3(0.0f, 0.20f, 0.0f);
}

void ParticleSystem::update(float dt, const PhysicsWorld& world) {
    if (dt <= 0.0f) {
        return;
    }

    emitForFrame(dt);

    const Vec3 gravity = world.getGravity();
    const float drag = world.getLinearDrag();
    std::size_t activeCount = 0;

    for (Particle& p : m_particles) {
        if (!p.active) {
            continue;
        }

        // Accumulate external accelerations: gravity + linear air drag.
        Vec3 accel = gravity - p.velocity * drag;

        // Vortex mode adds a tangential swirl force, gentle radial confinement, and lift.
        if (m_emitterMode == EmitterMode::Vortex) {
            const float radialDistSq = p.position.x * p.position.x + p.position.z * p.position.z;
            const float radialDist = std::sqrt(radialDistSq);
            const float safeDist = std::max(radialDist, 0.35f);

            // Tangential unit vector around +Y axis: (-z, 0, x) / r
            const Vec3 tangent(-p.position.z / safeDist, 0.0f, p.position.x / safeDist);
            const float swirlStrength = 16.5f / (0.65f + 0.35f * radialDist);
            accel += tangent * swirlStrength;

            // Pull particles gently toward a cohesive funnel radius that widens slightly with height.
            const float targetRadius = 0.95f + 0.22f * std::max(0.0f, p.position.y);
            if (radialDist > 1e-4f) {
                const Vec3 radialOut(p.position.x / radialDist, 0.0f, p.position.z / radialDist);
                const float radialError = targetRadius - radialDist;
                accel += radialOut * (radialError * 4.5f);
            }

            // Upward thermal lift counteracting gravity inside the vortex core.
            const float lift = std::max(0.0f, 12.2f - 0.85f * p.position.y);
            accel.y += lift;
        }

        p.acceleration = accel;

        // Semi-Implicit Euler integration: update velocity first, then position.
        p.velocity += p.acceleration * dt;
        p.position += p.velocity * dt;

        // Resolve bounding box and central spherical obstacle collisions.
        world.resolveCollisions(p);

        p.age += dt;
        if (p.age >= p.lifetime) {
            p.active = false;
            continue;
        }

        updateAppearance(p);
        ++activeCount;
    }

    m_activeCount = activeCount;
}

Particle* ParticleSystem::acquireParticle() {
    for (std::size_t i = 0; i < kMaxParticles; ++i) {
        const std::size_t idx = (m_searchCursor + i) % kMaxParticles;
        if (!m_particles[idx].active) {
            m_searchCursor = (idx + 1) % kMaxParticles;
            return &m_particles[idx];
        }
    }
    return nullptr;
}

void ParticleSystem::emitForFrame(float dt) {
    switch (m_emitterMode) {
        case EmitterMode::Fountain: {
            m_emitAccumulator += kFountainRate * dt;
            const std::size_t count = static_cast<std::size_t>(m_emitAccumulator);
            m_emitAccumulator -= static_cast<float>(count);
            for (std::size_t i = 0; i < count; ++i) {
                spawnFountainParticle();
            }
            break;
        }
        case EmitterMode::RadialBurst: {
            m_burstTimer += dt;
            if (m_burstTimer >= kBurstInterval) {
                m_burstTimer -= kBurstInterval;
                spawnRadialBurstBatch(kBurstBatchSize);
            }
            break;
        }
        case EmitterMode::Vortex: {
            m_emitAccumulator += kVortexRate * dt;
            const std::size_t count = static_cast<std::size_t>(m_emitAccumulator);
            m_emitAccumulator -= static_cast<float>(count);
            for (std::size_t i = 0; i < count; ++i) {
                spawnVortexParticle();
            }
            break;
        }
    }
}

void ParticleSystem::spawnFountainParticle() {
    Particle* p = acquireParticle();
    if (!p) {
        return;
    }

    const Vec3 origin = getEmitterOrigin();
    const float angle = randomRange(0.0f, kTwoPi);
    const float coneAngle = randomRange(0.0f, 0.30f); // ~17 deg half-angle cone
    const float sinCone = std::sin(coneAngle);
    const float cosCone = std::cos(coneAngle);

    const Vec3 dir(
        sinCone * std::cos(angle),
        cosCone,
        sinCone * std::sin(angle)
    );
    const float speed = randomRange(7.8f, 10.6f);

    p->position = origin + Vec3(randomRange(-0.08f, 0.08f), 0.0f, randomRange(-0.08f, 0.08f));
    p->velocity = dir * speed;
    p->acceleration = Vec3(0.0f, 0.0f, 0.0f);
    p->age = 0.0f;
    p->lifetime = randomRange(2.4f, 3.8f);
    p->size = randomRange(0.11f, 0.18f);
    p->active = true;
    updateAppearance(*p);
}

void ParticleSystem::spawnRadialBurstBatch(std::size_t count) {
    const Vec3 origin = getEmitterOrigin();

    for (std::size_t i = 0; i < count; ++i) {
        Particle* p = acquireParticle();
        if (!p) {
            break;
        }

        // Uniform spherical direction sampling: cos(phi) in [-1, 1], theta in [0, 2pi)
        const float theta = randomRange(0.0f, kTwoPi);
        const float z = randomRange(-1.0f, 1.0f);
        const float rXY = std::sqrt(std::max(0.0f, 1.0f - z * z));
        const Vec3 dir(rXY * std::cos(theta), z, rXY * std::sin(theta));
        const float speed = randomRange(4.5f, 10.2f);

        p->position = origin + dir * randomRange(0.0f, 0.12f);
        p->velocity = dir * speed;
        p->acceleration = Vec3(0.0f, 0.0f, 0.0f);
        p->age = 0.0f;
        p->lifetime = randomRange(1.4f, 2.5f);
        p->size = randomRange(0.12f, 0.21f);
        p->active = true;
        updateAppearance(*p);
    }
}

void ParticleSystem::spawnVortexParticle() {
    Particle* p = acquireParticle();
    if (!p) {
        return;
    }

    const Vec3 origin = getEmitterOrigin();
    const float theta = randomRange(0.0f, kTwoPi);
    const float radius = randomRange(0.35f, 1.45f);
    const float cosT = std::cos(theta);
    const float sinT = std::sin(theta);

    const Vec3 radialOffset(radius * cosT, randomRange(0.0f, 0.25f), radius * sinT);
    const Vec3 tangent(-sinT, 0.0f, cosT);

    p->position = origin + radialOffset;
    p->velocity = tangent * randomRange(3.2f, 5.2f) + Vec3(0.0f, randomRange(1.2f, 2.4f), 0.0f);
    p->acceleration = Vec3(0.0f, 0.0f, 0.0f);
    p->age = 0.0f;
    p->lifetime = randomRange(3.2f, 4.8f);
    p->size = randomRange(0.11f, 0.19f);
    p->active = true;
    updateAppearance(*p);
}

void ParticleSystem::updateAppearance(Particle& particle) const {
    const float t = std::clamp(particle.age / particle.lifetime, 0.0f, 1.0f);

    switch (m_emitterMode) {
        case EmitterMode::Fountain: {
            // Warm-to-cool gradient over lifetime: bright gold -> orange -> cyan -> deep blue
            const Vec3 warmCore(1.00f, 0.92f, 0.55f);
            const Vec3 warmMid(1.00f, 0.45f, 0.12f);
            const Vec3 coolMid(0.20f, 0.70f, 1.00f);
            const Vec3 coolEnd(0.15f, 0.25f, 0.80f);

            if (t < 0.30f) {
                particle.color = lerp(warmCore, warmMid, t / 0.30f);
            } else if (t < 0.65f) {
                particle.color = lerp(warmMid, coolMid, (t - 0.30f) / 0.35f);
            } else {
                particle.color = lerp(coolMid, coolEnd, (t - 0.65f) / 0.35f);
            }
            particle.alpha = 1.0f - t * t;
            break;
        }
        case EmitterMode::RadialBurst: {
            // Hot flash -> fiery amber -> crimson ember -> smoky violet
            const Vec3 flash(1.00f, 0.98f, 0.80f);
            const Vec3 amber(1.00f, 0.48f, 0.10f);
            const Vec3 crimson(0.85f, 0.14f, 0.08f);
            const Vec3 ember(0.32f, 0.22f, 0.42f);

            if (t < 0.20f) {
                particle.color = lerp(flash, amber, t / 0.20f);
            } else if (t < 0.58f) {
                particle.color = lerp(amber, crimson, (t - 0.20f) / 0.38f);
            } else {
                particle.color = lerp(crimson, ember, (t - 0.58f) / 0.42f);
            }
            particle.alpha = (1.0f - t) * (1.0f - 0.35f * t);
            break;
        }
        case EmitterMode::Vortex: {
            // Electric cyan -> azure -> violet swirl
            const Vec3 teal(0.25f, 0.98f, 0.85f);
            const Vec3 azure(0.20f, 0.55f, 1.00f);
            const Vec3 violet(0.78f, 0.32f, 0.98f);

            if (t < 0.50f) {
                particle.color = lerp(teal, azure, t / 0.50f);
            } else {
                particle.color = lerp(azure, violet, (t - 0.50f) / 0.50f);
            }
            // Gentle fade-in and fade-out
            const float fadeIn = std::min(1.0f, t / 0.08f);
            const float fadeOut = 1.0f - t * t;
            particle.alpha = fadeIn * fadeOut;
            break;
        }
    }
}

float ParticleSystem::randomRange(float minVal, float maxVal) {
    std::uniform_real_distribution<float> dist(minVal, maxVal);
    return dist(m_rng);
}
