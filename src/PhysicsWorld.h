#pragma once

#include "Particle.h"
#include "Vec3.h"

/// Encapsulates bounding volume, global physics parameters, and collision obstacles.
class PhysicsWorld {
public:
    PhysicsWorld();

    /// Reset physics parameters and obstacle position to defaults.
    void reset();

    /// Resolve bounding box (6 planes) and central sphere collisions for a particle.
    void resolveCollisions(Particle& particle) const;

    /// Move the central spherical obstacle along the X/Z plane, clamped to box bounds.
    void moveSphere(float dx, float dz);

    // Bounding volume accessors: [-5, 5] on X/Z, [0, 8] on Y
    const Vec3& getMinBounds() const { return m_minBounds; }
    const Vec3& getMaxBounds() const { return m_maxBounds; }

    // Gravity accessors/mutators
    const Vec3& getGravity() const { return m_gravity; }
    float getGravityY() const { return m_gravity.y; }
    void setGravityY(float gy);
    void adjustGravityY(float delta);

    // Linear air drag accessors/mutators
    float getLinearDrag() const { return m_linearDrag; }
    void setLinearDrag(float drag);

    // Restitution (bounciness) accessors/mutators
    float getRestitution() const { return m_restitution; }
    void setRestitution(float restitution);
    void adjustRestitution(float delta);

    // Tangential surface friction accessors/mutators
    float getFriction() const { return m_friction; }
    void setFriction(float friction);

    // Interactive spherical obstacle accessors
    const Vec3& getSphereCenter() const { return m_sphereCenter; }
    float getSphereRadius() const { return m_sphereRadius; }
    void resetSpherePosition();

private:
    void resolvePlaneCollision(Particle& particle, const Vec3& normal, float penetrationDepth, bool isFloor) const;
    void resolveSphereCollision(Particle& particle) const;

    Vec3 m_minBounds{-5.0f, 0.0f, -5.0f};
    Vec3 m_maxBounds{5.0f, 8.0f, 5.0f};

    Vec3 m_gravity{0.0f, -9.81f, 0.0f};
    float m_linearDrag = 0.14f;
    float m_restitution = 0.65f;
    float m_friction = 0.15f;

    Vec3 m_sphereCenter{0.0f, 1.85f, 0.0f};
    float m_sphereRadius = 0.90f;
};
