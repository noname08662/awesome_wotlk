#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <span>

namespace camera_action_cam {
inline constexpr float kNonZero = 2.3841858e-7f;

// retail's camera pitch clamp, 88 degrees
inline constexpr float kPitchLimit = 1.5358897f;

// the position offset sweep leaves an offset this short (squared) as it is
inline constexpr float kSweepMinSquared = 1e-6f;

inline float squaredLength(std::span<const float, 3> v) { return (v[0] * v[0] + v[1] * v[1]) + v[2] * v[2]; }

inline float minss(float a, float b) { return a < b ? a : b; }

inline float clamp01(float x) { return x >= 0.0f ? std::min(x, 1.0f) : 0.0f; }

inline float clampRadius(float radius) { return radius >= 0.0f ? std::min(radius, 100.0f) : 0.0f; }

inline float sign(float x) {
    if (x > 0.0f) { return 1.0f; }
    return x >= 0.0f ? 0.0f : -1.0f;
}

inline bool isThirdPerson(float desired_distance, uint32_t view_index) {
    return std::fabs(desired_distance) >= kNonZero && view_index - 1u <= 4u;
}

inline float chaserFactor(float omega, float dt) {
    const float x = omega * dt;
    return 1.0f / ((x * x * 0.235f * x + 1.0f) + (x * x * 0.48f + x));
}

struct Chaser {
    float value = 0.0f;
    float velocity = 0.0f;

    // true once value lands on target (snapped, velocity cleared)
    bool chase(float target, float omega, float dt, float epsilon = 0.0f) {
        const float delta = value - target;
        if (std::fabs(delta) > std::max(epsilon, 1e-5f)) {
            const float inv = chaserFactor(omega, dt);
            const float step = (delta * omega + velocity) * dt;
            value = (step + delta) * inv + target;
            velocity = (velocity - step * omega) * inv;
            if ((value - target) * delta > 0.0f) { return false; }
        }
        value = target;
        velocity = 0.0f;
        return true;
    }
};

struct Chaser2 {
    std::array<float, 2> value{};
    std::array<float, 2> velocity{};

    bool chase(std::span<const float, 2> target, float omega, float dt, float epsilon = 0.0f) {
        const float d0 = value[0] - target[0];
        const float d1 = value[1] - target[1];
        const float largest = std::fabs(d0) <= std::fabs(d1) ? d1 : d0;
        if (std::fabs(largest) > std::max(epsilon, 1e-5f)) {
            const float inv = chaserFactor(omega, dt);
            const float s0 = (d0 * omega + velocity[0]) * dt;
            const float s1 = (d1 * omega + velocity[1]) * dt;
            value[0] = (s0 + d0) * inv + target[0];
            value[1] = (s1 + d1) * inv + target[1];
            velocity[0] = (velocity[0] - s0 * omega) * inv;
            velocity[1] = (velocity[1] - s1 * omega) * inv;
            if ((value[0] - target[0]) * d0 + (value[1] - target[1]) * d1 > 0.0f) { return false; }
        }
        value[0] = target[0];
        value[1] = target[1];
        velocity[0] = 0.0f;
        velocity[1] = 0.0f;
        return true;
    }
};

static_assert(std::bit_cast<uint32_t>(std::numbers::pi_v<float>) == 0x40490FDBu);  // the float 3.1415927f

inline float normalizeAnglePi(float angle) {
    const float r = std::fmod(angle, 6.2831855f);
    if (r < -std::numbers::pi_v<float>) { return r + 6.2831855f; }
    if (r > std::numbers::pi_v<float>) { return r + -6.2831855f; }
    return r;
}

inline float vectorPitch(float x, float y, float z) {
    const float length = std::sqrt(x * x + y * y + z * z);
    if (std::fabs(length) < kNonZero) { return 0.0f; }
    const float sine = z / length;
    if (sine >= 1.0f) { return -1.5707964f; }
    if (sine <= -1.0f) { return 1.5707964f; }
    return std::asin(-sine);
}

inline void rotatePitch(float (&rows)[3][3], float angle) {
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    for (int i = 0; i < 3; ++i) {
        const float forward = rows[0][i];
        const float up = rows[2][i];
        rows[0][i] = c * forward - s * up;
        rows[2][i] = s * forward + c * up;
    }
}

struct Direction {
    float x;
    float y;
    float z;
};

struct Euler {
    float yaw;
    float pitch;  // > 0 down
    float roll;
};

inline Euler eulerAngles(const float (&rows)[3][3]) {
    const float fz = rows[0][2];
    if (fz >= 0.99999988f) { return {.yaw = std::atan2(-rows[1][0], -rows[2][0]), .pitch = -1.5707964f, .roll = 0.0f}; }
    if (fz > -0.99999988f) {
        return {
            .yaw = std::atan2(rows[0][1], rows[0][0]),
            .pitch = std::asin(-fz),
            .roll = std::atan2(rows[1][2], rows[2][2])
        };
    }
    return {.yaw = -std::atan2(rows[1][0], rows[2][0]), .pitch = 1.5707964f, .roll = 0.0f};
}

inline Direction eulerForward(float yaw, float pitch) {
    const float cp = std::cos(pitch);
    return {.x = std::cos(yaw) * cp, .y = std::sin(yaw) * cp, .z = -std::sin(pitch)};
}

inline void forwardMatrix(float (&rows)[3][3], float x, float y, float z) {
    const float length_sq = (y * y + x * x) + z * z;
    if (length_sq > kNonZero) {
        const float inv = 1.0f / std::sqrt(length_sq);
        x = inv * x;
        y = y * inv;
        z = inv * z;
    } else {
        x = 1.0f;
        y = 0.0f;
        z = 0.0f;
    }
    float keep = 1.0f;
    float hint = 0.0f;
    if (std::fabs(std::fabs(z) - 1.0f) < kNonZero) {
        hint = 1.0f;
        keep = 0.0f;
    }
    float lx = hint * z - y * keep;
    float ly = x * keep;
    float lz = -(x * hint);
    const float inv = 1.0f / std::sqrt((ly * ly + lx * lx) + lz * lz);
    lx = lx * inv;
    ly = ly * inv;
    lz = lz * inv;
    rows[0][0] = x;
    rows[0][1] = y;
    rows[0][2] = z;
    rows[1][0] = lx;
    rows[1][1] = ly;
    rows[1][2] = lz;
    rows[2][0] = lz * y - ly * z;
    rows[2][1] = lx * z - lz * x;
    rows[2][2] = ly * x - y * lx;
}
}  // namespace camera_action_cam
