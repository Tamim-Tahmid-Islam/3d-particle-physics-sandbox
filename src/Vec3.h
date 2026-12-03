#pragma once

#include <cmath>

/// Lightweight 3D vector math utility for physics and rendering calculations.
struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    constexpr Vec3() = default;
    constexpr Vec3(float xVal, float yVal, float zVal) : x(xVal), y(yVal), z(zVal) {}

    constexpr Vec3 operator+(const Vec3& rhs) const {
        return Vec3(x + rhs.x, y + rhs.y, z + rhs.z);
    }

    constexpr Vec3 operator-(const Vec3& rhs) const {
        return Vec3(x - rhs.x, y - rhs.y, z - rhs.z);
    }

    constexpr Vec3 operator-() const {
        return Vec3(-x, -y, -z);
    }

    constexpr Vec3 operator*(float scalar) const {
        return Vec3(x * scalar, y * scalar, z * scalar);
    }

    constexpr Vec3 operator/(float scalar) const {
        return Vec3(x / scalar, y / scalar, z / scalar);
    }

    Vec3& operator+=(const Vec3& rhs) {
        x += rhs.x;
        y += rhs.y;
        z += rhs.z;
        return *this;
    }

    Vec3& operator-=(const Vec3& rhs) {
        x -= rhs.x;
        y -= rhs.y;
        z -= rhs.z;
        return *this;
    }

    Vec3& operator*=(float scalar) {
        x *= scalar;
        y *= scalar;
        z *= scalar;
        return *this;
    }

    Vec3& operator/=(float scalar) {
        x /= scalar;
        y /= scalar;
        z /= scalar;
        return *this;
    }

    constexpr float dot(const Vec3& rhs) const {
        return x * rhs.x + y * rhs.y + z * rhs.z;
    }

    constexpr Vec3 cross(const Vec3& rhs) const {
        return Vec3(
            y * rhs.z - z * rhs.y,
            z * rhs.x - x * rhs.z,
            x * rhs.y - y * rhs.x
        );
    }

    constexpr float lengthSquared() const {
        return x * x + y * y + z * z;
    }

    float length() const {
        return std::sqrt(lengthSquared());
    }

    Vec3 normalized() const {
        const float len = length();
        if (len <= 1e-6f) {
            return Vec3(0.0f, 0.0f, 0.0f);
        }
        return *this / len;
    }

    void normalize() {
        const float len = length();
        if (len > 1e-6f) {
            *this /= len;
        } else {
            x = 0.0f;
            y = 0.0f;
            z = 0.0f;
        }
    }

    /// Standard mirror reflection across unit normal: r = v - 2 * dot(v, n) * n
    Vec3 reflected(const Vec3& unitNormal) const {
        return *this - unitNormal * (2.0f * dot(unitNormal));
    }

    /// Elastic reflection with restitution coefficient e in [0, 1]:
    /// v' = v - (1 + e) * dot(v, n) * n
    Vec3 reflectedWithRestitution(const Vec3& unitNormal, float restitution) const {
        return *this - unitNormal * ((1.0f + restitution) * dot(unitNormal));
    }
};

constexpr Vec3 operator*(float scalar, const Vec3& v) {
    return Vec3(v.x * scalar, v.y * scalar, v.z * scalar);
}

inline constexpr float dot(const Vec3& a, const Vec3& b) {
    return a.dot(b);
}

inline constexpr Vec3 cross(const Vec3& a, const Vec3& b) {
    return a.cross(b);
}

inline constexpr Vec3 lerp(const Vec3& a, const Vec3& b, float t) {
    return a + (b - a) * t;
}
