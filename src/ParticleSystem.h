#pragma once

#include "Particle.h"
#include "PhysicsWorld.h"
#include "Vec3.h"

#include <cstddef>
#include <random>
#include <vector>

/// Fixed-capacity particle object pool and Semi-Implicit Euler simulation engine.
/// Completely decoupled from OpenGL rendering calls.
class ParticleSystem {
public:
    static constexpr std::size_t kMaxParticles = 15000;

    ParticleSystem();

    /// Clear all active particles and reset emitter timers.
    void reset();

    /// Advance particle emission and physics integration by dt seconds.
    void update(float dt, const PhysicsWorld& world);

    /// Switch emitter preset at runtime.
    void setEmitterMode(EmitterMode mode);
    EmitterMode getEmitterMode() const { return m_emitterMode; }

    /// World-space emitter origin for the currently active preset.
    Vec3 getEmitterOrigin() const;

    std::size_t getActiveCount() const { return m_activeCount; }
    std::size_t getCapacity() const { return kMaxParticles; }
    const std::vector<Particle>& getParticles() const { return m_particles; }

private:
    Particle* acquireParticle();
    void emitForFrame(float dt);
    void spawnFountainParticle();
    void spawnRadialBurstBatch(std::size_t count);
    void spawnVortexParticle();

    void updateAppearance(Particle& particle) const;
    float randomRange(float minVal, float maxVal);

    std::vector<Particle> m_particles;
    std::size_t m_searchCursor = 0;
    std::size_t m_activeCount = 0;

    EmitterMode m_emitterMode = EmitterMode::Fountain;
    float m_emitAccumulator = 0.0f;
    float m_burstTimer = 0.0f;

    std::mt19937 m_rng;
};
