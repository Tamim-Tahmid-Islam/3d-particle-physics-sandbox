#pragma once

#include "Vec3.h"

/// Spherical orbit camera with yaw/pitch orbiting, zoom clamping, and view presets.
class Camera {
public:
    Camera();

    void reset();
    void applyPreset(int presetIndex);

    void orbit(float deltaYawDeg, float deltaPitchDeg);
    void zoom(float deltaDistance);

    Vec3 getPosition() const;
    const Vec3& getTarget() const { return m_target; }
    Vec3 getUp() const { return Vec3(0.0f, 1.0f, 0.0f); }

    /// Orthonormal camera basis vectors (right, up, forward) for billboarding.
    void getBasis(Vec3& outRight, Vec3& outUp, Vec3& outForward) const;

    float getYaw() const { return m_yawDeg; }
    float getPitch() const { return m_pitchDeg; }
    float getDistance() const { return m_distance; }

private:
    Vec3 m_target{0.0f, 3.0f, 0.0f};
    float m_yawDeg = 38.0f;
    float m_pitchDeg = 22.0f;
    float m_distance = 15.5f;
};
