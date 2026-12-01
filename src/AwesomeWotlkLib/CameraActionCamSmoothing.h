#pragma once

#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <span>

#include "CameraActionCamMath.h"
#include "CameraActionCamTarget.h"

namespace camera_action_cam {
struct HeadMovement {
    struct Gate {
        bool telescope;
        bool barber_shop;
        bool on_taxi;
        bool keep_centered;  // CameraKeepCharacterCentered
        float strength;      // test_cameraHeadMovementStrength
        float range_scale;   // test_cameraHeadMovementRangeScale
        float radius;        // the unit's selection radius
        float distance;      // distance_
    };

    struct StrengthInput {
        bool barber_shop;
        bool moving;   // eStateMoving
        bool falling;  // the movement's falling flag
        bool mounted;
        float radius;
        float distance;          // distance_
        float desired_distance;  // the zoom target
        float strength;
        float range_scale;
        float standing_strength;  // test_cameraHeadMovementStandingStrength
        float moving_strength;    // test_cameraHeadMovementMovingStrength
    };

    struct Head {
        bool has_top;
        std::array<float, 3> top;
        bool has_breath;
        std::array<float, 3> breath;
        std::array<float, 3> origin;
        // the pivot height plus last frame's pivot height lag (the head block runs before UpdateTargetSmoothing)
        float height;
    };

    std::array<float, 3> target{};  // the head relative to the pivot, held inside the dead zone
    std::array<float, 3> offset{};  // the damped shift
    float dead_zone = 0.0f;

    void reset(float dead_zone_cvar) {
        target[0] = target[1] = target[2] = 0.0f;
        dead_zone = dead_zone_cvar;
    }

    static bool isActive(const Gate& in) {
        if (in.telescope || in.barber_shop || in.strength <= 0.0f || in.keep_centered) { return false; }
        const float r = zoomKnee(in.radius);
        const float full_range = in.range_scale * r;
        return minss(full_range + full_range, r * 30.0f) + full_range >= in.distance && !in.on_taxi;
    }

    static float strength(const StrengthInput& in) {
        if (in.barber_shop) { return 1.0f; }
        if (std::fabs(in.standing_strength) < kNonZero && !in.moving && !in.falling) { return 0.0f; }
        const float r = zoomKnee(in.radius);
        const float full_range = in.range_scale * r;
        const float faded = clamp01((in.distance - full_range) / minss(full_range + full_range, r * 30.0f));
        const float kind = in.moving ? in.moving_strength : in.standing_strength;
        float k = kind * in.strength;
        if (std::fabs(in.desired_distance) < kNonZero) { k = (in.strength + in.strength) * kind; }
        if (in.mounted) { k = k * 0.5f; }
        return (1.0f - faded) * clamp01(k);
    }

    void follow(const Head& in) {
        std::array<float, 3> point{};
        if (in.has_top && in.has_breath) {
            for (int i = 0; i < 3; ++i) {
                point[i] = (in.top[i] - in.breath[i]) * 0.5f + in.breath[i];
            }
        } else if (in.has_top || in.has_breath) {
            const std::array<float, 3>& p = in.has_top ? in.top : in.breath;
            for (int i = 0; i < 3; ++i) {
                point[i] = p[i];
            }
        } else {
            return;
        }
        const std::array delta{
            (point[0] - in.origin[0]) - target[0],
            (point[1] - in.origin[1]) - target[1],
            ((point[2] - in.origin[2]) - in.height) - target[2],
        };
        for (int i = 0; i < 3; ++i) {
            const float out = std::fabs(delta[i]);
            if (out > dead_zone) { target[i] = (out - dead_zone) * sign(delta[i]) + target[i]; }
        }
    }

    void rideHeight(float old_height, float new_height) { target[2] = (old_height - new_height) + target[2]; }

    static float dampRate(float desired_distance, bool moving, float standing, float moving_rate, float first_person) {
        if (std::fabs(desired_distance) < kNonZero) { return first_person; }
        return moving ? moving_rate : standing;
    }

    void updateOffset(bool active, float k, float rate, float dt) {
        std::array<float, 3> goal{};
        if (active) {
            for (int i = 0; i < 3; ++i) {
                goal[i] = k * target[i];
            }
        }
        const std::array delta{goal[0] - offset[0], goal[1] - offset[1], goal[2] - offset[2]};
        const float e = std::exp(-(rate * dt));
        for (int i = 0; i < 3; ++i) {
            offset[i] = goal[i] - delta[i] * e;
        }
    }

    [[nodiscard]]
    bool zero() const {
        return offset[0] == 0.0f && offset[1] == 0.0f && offset[2] == 0.0f;
    }

    [[nodiscard]]
    bool sweepable() const {
        return squaredLength(offset) > kSweepMinSquared;
    }
};

inline float fallSpeed(uint32_t fall_time_ms, float fall_velocity, bool slow_fall) {
    constexpr auto kGravity = std::bit_cast<float>(0x419A542Fu);          // 19.291105
    constexpr auto kSlowFallGravity = std::bit_cast<float>(0x40A6ACD7u);  // 5.2085986
    constexpr auto kTerminal = std::bit_cast<float>(0x4270978Eu);         // 60.148003
    const float terminal = slow_fall ? 7.0f : kTerminal;
    const float gravity = slow_fall ? kSlowFallGravity : kGravity;
    float t = static_cast<float>(fall_time_ms) * 0.001f;
    float v = minss(terminal, fall_velocity);  // a NaN velocity stays
    if (!(v >= 0.0f)) {
        const float apex = -(v / kGravity);
        if (apex >= t) { return kGravity * t + v; }
        t = t - apex;
        v = 0.0f;
    }
    return minss(gravity * t + v, terminal);
}

struct PivotHeightLag {
    // the camera target unit's movement, for retail's tests of it
    struct Movement {
        bool swimming;
        bool flying;
        bool falling;
        bool slow_fall;
        bool on_taxi;
        bool on_spline;
        uint32_t fall_time_ms;
        float fall_velocity;
    };

    struct Input {
        bool keep_centered;
        bool reduce_movement;
        int32_t z_smooth;  // cameraZSmooth: 0 off, 1 while moving, 2 also standing still
        bool telescope;
        bool barber_shop;
        bool movement_allows;           // allows(the unit's movement); true for a target that isn't a unit
        std::array<float, 3> position;  // the target's
        float distance;                 // distance_
        float desired_distance;
        bool head_movement_active;  // the head block's flag, as UpdateTargetSmoothing has it
        float dt;
    };

    static bool allows(const Movement& m) {
        constexpr auto kMaxFallSpeed = std::bit_cast<float>(0x40F0978Eu);  // 7.5185
        if (fallSpeed(m.fall_time_ms, m.fall_velocity, m.slow_fall) > kMaxFallSpeed) { return false; }
        if (m.on_taxi || m.swimming || m.flying) { return false; }
        // ucomiss/jnz: a NaN speed counts as 0
        if (m.falling && (m.fall_velocity < 0.0f || m.fall_velocity > 0.0f)) { return false; }
        return !m.on_spline;
    }

    static uint32_t fallTime(bool falling, uint32_t fall_time_ms) { return falling ? fall_time_ms : 0; }

    float lag = 0.0f;
    std::array<float, 3> last_position{};  // the target's, last update
    float last_distance = 0.0f;            // distance_, last update
    bool armed = false;                    // this frame's z motion goes into the lag

    void update(const Input& in) {
        constexpr auto kMovedSq = std::bit_cast<float>(0x37D1B717u);  // 2.5e-5
        constexpr auto kSteady = std::bit_cast<float>(0x3BA3D70Au);   // 0.005
        constexpr auto kInv14 = std::bit_cast<float>(0x3D924925u);    // 1/14
        float k = 3.0f;
        float rate = 0.1f;
        float low = -2.0f;
        float high = 2.0f;
        bool arm = false;
        if (!in.keep_centered && in.reduce_movement && in.z_smooth != 0 && !in.telescope && !in.barber_shop &&
            in.movement_allows) {
            arm = true;
            const float dx = in.position[0] - last_position[0];
            const float dy = in.position[1] - last_position[1];
            const float dz = in.position[2] - last_position[2];
            const bool moved = dx * dx + dy * dy + dz * dz > kMovedSq;
            const bool steady = !(std::fabs(in.distance - last_distance) >= kSteady);  // setb: NaN is steady
            const bool third_person = std::fabs(in.desired_distance) >= kNonZero;
            if (third_person && !in.head_movement_active && !moved && steady && in.distance > 2.5f &&
                in.z_smooth <= 1) {
                // standing still in mode 1: the lag holds, and the next frame's motion doesn't count
                arm = false;
                k = 0.0f;
            } else if (armed) {
                float speed;
                if (third_person) {
                    const float t = clamp01((in.distance - 1.0f) * kInv14);
                    const float u = 1.0f - t;
                    speed = t * 0.8f + u;
                    low = t * -1.5f - u * 0.45f;
                    high = u * 0.3f + t;
                    rate = u * 0.05f + t * 0.1f;
                } else {
                    low = -0.3f;
                    high = 0.3f;
                    speed = 1.5f;
                    rate = 0.1f;
                }
                if (moved) {
                    k = speed * 21.0f;
                } else {
                    k = speed * 12.0f;
                    if (steady) { rate = rate * 8.0f; }
                }
                lag = lag - dz;
            }
        }
        armed = arm;
        if (std::fabs(k) >= kNonZero) {
            const float eased = std::exp(-(k * in.dt)) * lag;
            const float step = rate * in.dt;
            const float v = std::fabs(eased) > step ? eased - sign(lag) * step : 0.0f;
            lag = v >= low ? (v < high ? v : high) : low;
        }
        last_position[0] = in.position[0];
        last_position[1] = in.position[1];
        last_position[2] = in.position[2];
        last_distance = in.distance;
    }

    void retarget(std::span<const float, 3> target_position, float distance) {
        clearTarget(target_position, distance);
        lag = 0.0f;
    }

    void clearTarget(std::span<const float, 3> target_position, float distance) {
        last_position[0] = target_position[0];
        last_position[1] = target_position[1];
        last_position[2] = target_position[2];
        last_distance = distance;
        armed = false;
    }
};

struct HeightLagWindow {
    float lag;
    float height;  // height_ as found
    float target;  // smooth_height_.target
    float start_value;
    uint32_t start_time;
    float opened_height;  // as open() left them
    float opened_start_value;

    static HeightLagWindow open(float lag, float& height, float& target, float& start_value, uint32_t start_time) {
        HeightLagWindow w{
            .lag = lag,
            .height = height,
            .target = target,
            .start_value = start_value,
            .start_time = start_time,
            .opened_height = height + lag,
            .opened_start_value = start_value + lag
        };
        height = w.opened_height;
        target = target + lag;
        start_value = w.opened_start_value;
        return w;
    }

    void close(float& height_out, float& target_out, float& start_value_out, uint32_t start_time_now) const {
        const bool snapped = std::bit_cast<uint32_t>(height_out) != std::bit_cast<uint32_t>(opened_height) ||
            std::bit_cast<uint32_t>(start_value_out) != std::bit_cast<uint32_t>(opened_start_value) ||
            start_time_now != start_time;
        if (snapped) {
            height_out = height_out - lag;
            start_value_out = start_value_out - lag;
        } else {
            height_out = height;
            start_value_out = start_value;
        }
        target_out = target;
    }
};
}  // namespace camera_action_cam
