#include "PhysicsWorld.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kMinGravityY = -30.0f;
constexpr float kMaxGravityY = 10.0f;
constexpr float kFloorSettleSpeed = 0.40f;
constexpr float kSurfaceEpsilon = 0.002f;
} // namespace

PhysicsWorld::PhysicsWorld() {
    reset();
}

void PhysicsWorld::reset() {
    m_minBounds = Vec3(-5.0f, 0.0f, -5.0f);
    m_maxBounds = Vec3(5.0f, 8.0f, 5.0f);
    m_gravity = Vec3(0.0f, -9.81f, 0.0f);
    m_linearDrag = 0.14f;
    m_restitution = 0.65f;
    m_friction = 0.15f;
    resetSpherePosition();
}

void PhysicsWorld::resetSpherePosition() {
    m_sphereCenter = Vec3(0.0f, 1.85f, 0.0f);
}

void PhysicsWorld::setGravityY(float gy) {
    m_gravity.y = std::clamp(gy, kMinGravityY, kMaxGravityY);
}

void PhysicsWorld::adjustGravityY(float delta) {
    setGravityY(m_gravity.y + delta);
}

void PhysicsWorld::setLinearDrag(float drag) {
    m_linearDrag = std::clamp(drag, 0.0f, 5.0f);
}

void PhysicsWorld::setRestitution(float restitution) {
    m_restitution = std::clamp(restitution, 0.0f, 1.0f);
}

void PhysicsWorld::adjustRestitution(float delta) {
    setRestitution(m_restitution + delta);
}

void PhysicsWorld::setFriction(float friction) {
    m_friction = std::clamp(friction, 0.0f, 1.0f);
}

void PhysicsWorld::moveSphere(float dx, float dz) {
    const float minX = m_minBounds.x + m_sphereRadius;
    const float maxX = m_maxBounds.x - m_sphereRadius;
    const float minZ = m_minBounds.z + m_sphereRadius;
    const float maxZ = m_maxBounds.z - m_sphereRadius;

    m_sphereCenter.x = std::clamp(m_sphereCenter.x + dx, minX, maxX);
    m_sphereCenter.z = std::clamp(m_sphereCenter.z + dz, minZ, maxZ);
}

void PhysicsWorld::resolveCollisions(Particle& particle) const {
    // 1. Central spherical obstacle collision
    resolveSphereCollision(particle);

    // 2. Bounding box plane collisions (all 6 faces)
    if (particle.position.x < m_minBounds.x) {
        const float depth = m_minBounds.x - particle.position.x;
        particle.position.x = m_minBounds.x;
        resolvePlaneCollision(particle, Vec3(1.0f, 0.0f, 0.0f), depth, false);
    } else if (particle.position.x > m_maxBounds.x) {
        const float depth = particle.position.x - m_maxBounds.x;
        particle.position.x = m_maxBounds.x;
        resolvePlaneCollision(particle, Vec3(-1.0f, 0.0f, 0.0f), depth, false);
    }

    if (particle.position.y < m_minBounds.y) {
        const float depth = m_minBounds.y - particle.position.y;
        particle.position.y = m_minBounds.y;
        resolvePlaneCollision(particle, Vec3(0.0f, 1.0f, 0.0f), depth, true);
    } else if (particle.position.y > m_maxBounds.y) {
        const float depth = particle.position.y - m_maxBounds.y;
        particle.position.y = m_maxBounds.y;
        resolvePlaneCollision(particle, Vec3(0.0f, -1.0f, 0.0f), depth, false);
    }

    if (particle.position.z < m_minBounds.z) {
        const float depth = m_minBounds.z - particle.position.z;
        particle.position.z = m_minBounds.z;
        resolvePlaneCollision(particle, Vec3(0.0f, 0.0f, 1.0f), depth, false);
    } else if (particle.position.z > m_maxBounds.z) {
        const float depth = particle.position.z - m_maxBounds.z;
        particle.position.z = m_maxBounds.z;
        resolvePlaneCollision(particle, Vec3(0.0f, 0.0f, -1.0f), depth, false);
    }
}

void PhysicsWorld::resolvePlaneCollision(Particle& particle, const Vec3& normal, float /*penetrationDepth*/, bool isFloor) const {
    const float vnScalar = dot(particle.velocity, normal);
    if (vnScalar >= 0.0f) {
        return;
    }

    // Floor settling clamp prevents infinite micro-bounce jitter under downward gravity.
    if (isFloor && m_gravity.y < 0.0f && std::abs(vnScalar) < kFloorSettleSpeed) {
        particle.position.y = m_minBounds.y;
        particle.velocity.y = 0.0f;
        const float slideDamping = 1.0f - std::min(1.0f, m_friction * 2.0f);
        particle.velocity.x *= slideDamping;
        particle.velocity.z *= slideDamping;
        return;
    }

    // Decompose velocity into normal and tangential components, then apply
    // v' = v - (1 + e)(v . n)n along the normal and surface friction tangentially.
    const Vec3 vNormal = normal * vnScalar;
    const Vec3 vTangent = particle.velocity - vNormal;
    const Vec3 reflected = particle.velocity.reflectedWithRestitution(normal, m_restitution);
    const Vec3 reflectedNormal = normal * dot(reflected, normal);
    particle.velocity = vTangent * (1.0f - m_friction) + reflectedNormal;
}

void PhysicsWorld::resolveSphereCollision(Particle& particle) const {
    const Vec3 offset = particle.position - m_sphereCenter;
    const float distSq = offset.lengthSquared();
    const float radius = m_sphereRadius;

    if (distSq >= radius * radius) {
        return;
    }

    const float dist = std::sqrt(distSq);
    const Vec3 normal = (dist > 1e-5f) ? (offset / dist) : Vec3(0.0f, 1.0f, 0.0f);

    // Push particle cleanly onto the sphere exterior before reflecting velocity.
    particle.position = m_sphereCenter + normal * (radius + kSurfaceEpsilon);

    const float vnScalar = dot(particle.velocity, normal);
    if (vnScalar < 0.0f) {
        const Vec3 vNormal = normal * vnScalar;
        const Vec3 vTangent = particle.velocity - vNormal;
        const Vec3 reflected = particle.velocity.reflectedWithRestitution(normal, m_restitution);
        const Vec3 reflectedNormal = normal * dot(reflected, normal);
        particle.velocity = vTangent * (1.0f - m_friction) + reflectedNormal;
    }
}
