#include "Camera.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
constexpr float kMinPitchDeg = -85.0f;
constexpr float kMaxPitchDeg = 85.0f;
constexpr float kMinDistance = 4.5f;
constexpr float kMaxDistance = 36.0f;
} // namespace

Camera::Camera() {
    reset();
}

void Camera::reset() {
    applyPreset(0);
}

void Camera::applyPreset(int presetIndex) {
    m_target = Vec3(0.0f, 3.0f, 0.0f);
    switch (presetIndex) {
        case 0: // Default 3/4 perspective
            m_yawDeg = 38.0f;
            m_pitchDeg = 22.0f;
            m_distance = 15.5f;
            break;
        case 1: // Front elevation
            m_yawDeg = 0.0f;
            m_pitchDeg = 10.0f;
            m_distance = 15.0f;
            break;
        case 2: // Top-down overview
            m_yawDeg = 0.0f;
            m_pitchDeg = 80.0f;
            m_distance = 16.5f;
            break;
        case 3: // Low hero angle
            m_yawDeg = -42.0f;
            m_pitchDeg = 8.0f;
            m_distance = 13.0f;
            break;
        default:
            break;
    }
}

void Camera::orbit(float deltaYawDeg, float deltaPitchDeg) {
    m_yawDeg += deltaYawDeg;
    m_pitchDeg = std::clamp(m_pitchDeg + deltaPitchDeg, kMinPitchDeg, kMaxPitchDeg);
}

void Camera::zoom(float deltaDistance) {
    m_distance = std::clamp(m_distance + deltaDistance, kMinDistance, kMaxDistance);
}

Vec3 Camera::getPosition() const {
    const float yawRad = m_yawDeg * kDegToRad;
    const float pitchRad = m_pitchDeg * kDegToRad;
    const float cosPitch = std::cos(pitchRad);

    return Vec3(
        m_target.x + m_distance * cosPitch * std::sin(yawRad),
        m_target.y + m_distance * std::sin(pitchRad),
        m_target.z + m_distance * cosPitch * std::cos(yawRad)
    );
}

void Camera::getBasis(Vec3& outRight, Vec3& outUp, Vec3& outForward) const {
    const Vec3 pos = getPosition();
    outForward = (m_target - pos).normalized();
    outRight = cross(outForward, Vec3(0.0f, 1.0f, 0.0f)).normalized();
    outUp = cross(outRight, outForward).normalized();
}
