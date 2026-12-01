#pragma once

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

#include "CameraActionCamMath.h"

namespace camera_action_cam {
inline bool isOverShoulderEnabled(
    float shoulder, float desired_distance, uint32_t view_index, bool keep_centered, bool reduce_movement) {
    return !keep_centered && !reduce_movement && shoulder != 0.0f && isThirdPerson(desired_distance, view_index);
}

inline bool isOverShoulderRequested(float shoulder, bool keep_centered, bool reduce_movement) {
    return shoulder != 0.0f && !keep_centered && !reduce_movement;
}

struct OverShoulder {
    struct Input {
        bool enabled;        // isOverShoulderEnabled
        float shoulder;      // test_cameraOverShoulder
        float radius;        // the target's selection radius (a mount's box grows it)
        bool self_targeted;  // the target is the active player, who has itself targeted
        bool mounted;
    };

    Chaser chaser;

    // off and at rest: the offset stays untouched
    [[nodiscard]]
    bool idle(bool enabled) const {
        return !enabled && std::fabs(chaser.value) < kNonZero;
    }

    // the shift along the left vector
    float update(const Input& in, float dt) {
        float shoulder = in.enabled ? in.shoulder : 0.0f;
        if (shoulder > 0.0f) {
            if (in.self_targeted) {
                shoulder = 0.0f;
            } else if (in.mounted) {
                shoulder *= 0.1f;
            }
        }
        if (std::fabs(shoulder) >= kNonZero || std::fabs(chaser.value) >= kNonZero) {
            chaser.chase(-(clampRadius(in.radius) * shoulder), 30.0f, dt);
        }
        return chaser.value;
    }
};

// retail's collision margin with a world loaded (3.3.5a: 0.111)
inline constexpr float kCollisionMargin = 0.20000096f;
static_assert(std::bit_cast<std::uint32_t>(kCollisionMargin) == 0x3E4CCD0Du);
// the snap's step: margin + 2^-20, folded into one constant as 3.3.5a's is
inline constexpr float kCollisionSnapStep = 0.20000191f;
static_assert(std::bit_cast<std::uint32_t>(kCollisionSnapStep) == 0x3E4CCD4Du);

// 3.3.5a's camera minimum height (0x00A1E324): FinishLoadingTarget's floor for the target heights
inline constexpr float kMinHeight = 0.8333333f;
static_assert(std::bit_cast<std::uint32_t>(kMinHeight) == 0x3F555555u);
// retail's floor under PLAYER_LOCAL_FLAG_OVERRIDE_CAMERA_MIN_HEIGHT, set around DestroyUnitMount's camera retarget
inline constexpr float kOverrideMinHeight = 0.25f;

struct PositionOffset {
    static constexpr float kMargin = kCollisionMargin;

    // the swept box's eight corners
    using Corners = std::array<std::array<float, 3>, 8>;

    static void diagonal(std::span<float, 3> end, std::span<const float, 3> look) {
        for (int i = 0; i < 3; ++i) {
            end[i] = end[i] + look[i];
        }
    }

    static void rayHit(float t, std::span<float, 3> look) {
        for (float& v : look) {
            v = t * v;
        }
    }

    static void carry(std::span<const float, 3> shoulder, std::span<const float, 3> ray, float from, float to,
        std::span<float, 3> cut, std::span<float, 3> offset) {
        std::array<float, 3> kept{};
        keep(ray, from, to, kept);
        for (int i = 0; i < 3; ++i) {
            cut[i] = ray[i] - kept[i];
            offset[i] = (shoulder[i] - kept[i]) + offset[i];
        }
    }

    static void keep(std::span<const float, 3> ray, float from, float to, std::span<float, 3> kept) {
        for (int i = 0; i < 3; ++i) {
            kept[i] = ray[i];
        }
        if (std::fabs(from - to) >= kNonZero && std::fabs(to) >= kNonZero) {
            const float k = to / from;
            for (int i = 0; i < 3; ++i) {
                kept[i] = k * ray[i];
            }
        }
    }

    static float marginStep(float from, float distance) {
        if (std::fabs(from - distance) < kNonZero) { return distance; }
        const float d = distance - kMargin;
        return d > 0.0f ? d : 0.0f;
    }

    // not retail (the spring arm): the share of the shoulder shift kept on the cleared diagonal, carry's to / from
    static float diagonalShare(float from, float to) { return std::fabs(from - to) >= kNonZero ? to / from : 1.0f; }

    // not retail (the spring arm), in place of carry: the camera keeps share `held` (at least the diagonal's) of the
    // shoulder shift, so a wall pulls it in along the cleared diagonal instead of the sweep cutting it sideways. lead
    // takes the camera onto the diagonal, unswept; offset gets the share past it, swept
    static void springArm(std::span<const float, 3> shoulder, std::span<const float, 3> ray, float from, float to,
        float held, std::span<float, 3> cut, std::span<float, 3> lead, std::span<float, 3> offset) {
        std::array<float, 3> kept{};
        keep(ray, from, to, kept);
        const float diag = diagonalShare(from, to);
        const float k = held > diag ? held : diag;
        for (int i = 0; i < 3; ++i) {
            const float on = diag * shoulder[i];
            cut[i] = ray[i] - kept[i];
            lead[i] = on - kept[i];
            offset[i] = (k * shoulder[i] - on) + offset[i];
        }
    }

    static float distanceBoxHalf(float collision_radius) {
        const float inner = collision_radius > 0.1f ? collision_radius * 0.70710677f : 0.0f;
        float half = 0.25f;
        if (inner > 0.003f) {
            const float capped = inner - 0.002f;
            half = capped < half ? capped : half;
        }
        return half;
    }

    static float boxHalf(float collision_radius) {
        const float h = distanceBoxHalf(collision_radius) - 0.002f;
        return h > 0.001f ? h : 0.001f;
    }

    template <class Collide>
    static bool sweepSegment(std::span<const float, 3> from, std::span<const float, 3> to, float half,
        const Collide& collide, float& hit, float& range) {
        const float dx = to[0] - from[0];
        const float dy = to[1] - from[1];
        const float dz = to[2] - from[2];
        hit = 0.0f;
        range = 0.0f;
        std::array<float, 3> right{};
        std::array<float, 3> up{};
        float length = 0.0f;
        const float len = std::sqrt((dy * dy + dx * dx) + dz * dz);
        if (std::fabs(len) >= kNonZero) {
            const float inv = 1.0f / len;
            const float nx = inv * dx;
            const float ny = inv * dy;
            const float nz = inv * dz;
            const float mx = -nx;
            const float flat = std::sqrt(mx * mx + ny * ny);
            if (std::fabs(flat) >= kNonZero) {
                const float inv_flat = 1.0f / flat;
                right[0] = inv_flat * ny;
                right[1] = inv_flat * mx;
                const float ux = nz * right[1];
                const float uy = -(nz * right[0]);
                const float uz = ny * right[0] - nx * right[1];
                const float inv_up = 1.0f / std::sqrt((uy * uy + ux * ux) + uz * uz);
                up[0] = ux * inv_up;
                up[1] = uy * inv_up;
                up[2] = inv_up * uz;
            } else {
                right[0] = 1.0f;
                up[1] = -nz;
                up[2] = ny;
            }
            length = len;
        }
        range = length;
        if (!(std::fabs(length) >= kNonZero)) { return true; }

        const float ux = half * up[0];
        const float rx = half * right[0];
        const float rz = half * right[2];
        const float uz = half * up[2];
        const float uy = half * up[1];
        const float ry = half * right[1];
        Corners corners;
        const std::array ends{to, from};
        for (size_t e = 0; e < ends.size(); ++e) {
            const std::span<const float, 3> p = ends[e];
            const std::span<std::array<float, 3>> c = std::span(corners).subspan(4 * e, 4);
            c[0][0] = (p[0] + rx) - ux;
            c[0][1] = (p[1] + ry) - uy;
            c[0][2] = (p[2] + rz) - uz;
            c[1][0] = (p[0] + rx) + ux;
            c[1][1] = (p[1] + ry) + uy;
            c[1][2] = (p[2] + rz) + uz;
            c[2][0] = (p[0] - rx) + ux;
            c[2][1] = (p[1] - ry) + uy;
            c[2][2] = (p[2] - rz) + uz;
            c[3][0] = (p[0] - rx) - ux;
            c[3][1] = (p[1] - ry) - uy;
            c[3][2] = (p[2] - rz) - uz;
        }
        return collide(std::as_const(corners), hit);
    }

    static bool boxGate(bool shoulder, bool motion, bool head_on, bool head_easing) {
        return shoulder || motion || head_on || head_easing;
    }

    // retail's distance box skips a distance under this
    static constexpr float kDistanceBoxMin = 0.002f;

    template <class Collide>
    static bool distanceBox(std::span<const float, 3> pivot, std::span<const float, 3> camera, float half,
        const Collide& collide, float& distance, float& hit, float& range) {
        hit = 0.0f;
        range = 0.0f;
        if (!(distance >= kDistanceBoxMin)) { return false; }
        if (!sweepSegment(pivot, camera, half, collide, hit, range)) { return false; }
        if (!(std::fabs(range) >= kNonZero)) {
            distance = 0.0f;
            return true;
        }
        const float d = distance - range * hit;
        distance = d > 0.0f ? d : 0.0f;  // maxss
        return true;
    }

    template <class Segment, class Collide>
    static bool sweep(std::span<const float, 3> from, std::span<float, 3> offset, float margin, float half,
        const Segment& segment, const Collide& collide) {
        const float sq = squaredLength(offset);
        if (!(sq > kSweepMinSquared)) { return false; }
        const float len = std::sqrt(sq);
        float reach = margin + len;
        const float stretch = reach / len;
        std::array e{stretch * offset[0], stretch * offset[1], stretch * offset[2]};
        std::array to{e[0] + from[0], e[1] + from[1], e[2] + from[2]};

        const float sx = to[0] - from[0];
        const float sy = to[1] - from[1];
        const float sz = to[2] - from[2];
        if (std::fabs((sx * sx + sy * sy) + sz * sz) >= 1e-6f) {
            float t = 1.0f;
            if (segment(from, std::span<const float, 3>(to), t)) {
                for (int i = 0; i < 3; ++i) {
                    e[i] = t * e[i];
                    to[i] = e[i] + from[i];
                }
                reach = reach * t;
            }
        }

        if (!(reach > 0.001f)) {
            offset[0] = offset[1] = offset[2] = 0.0f;
            return true;
        }
        float hit = 0.0f;
        float range = 0.0f;
        if (sweepSegment(from, to, half, collide, hit, range)) {
            if (!(std::fabs(range) >= kNonZero)) {
                e[0] = e[1] = e[2] = 0.0f;
            } else {
                const float f = clamp01(1.0f - hit);
                reach = reach * f;
                for (float& v : e) {
                    v = v * f;
                }
                if (!(reach > 0.001f)) {
                    offset[0] = offset[1] = offset[2] = 0.0f;
                    return true;
                }
            }
        }
        const float back = reach - margin;
        const float k = (back > 0.0f ? back : 0.0f) / reach;
        for (int i = 0; i < 3; ++i) {
            offset[i] = e[i] * k;
        }
        return true;
    }
};

struct SweepShareHold {
    // the ease never reaches the share in floats: within this it lets go
    static constexpr float kSnap = 1e-4f;

    bool holding = false;
    float held = 0.0f;
    uint64_t target = 0;

    // |out| / |in|; an offset the sweep leaves alone is 1
    static float share(std::span<const float, 3> in, std::span<const float, 3> out) {
        const float a = squaredLength(in);
        if (!(a > kSweepMinSquared)) { return 1.0f; }
        return std::sqrt(squaredLength(out)) / std::sqrt(a);
    }

    void follow(uint64_t target_now) {
        if (target_now != target) { holding = false; }
        target = target_now;
    }

    void release() { holding = false; }

    float step(float share_now, float rate, float dt) {
        if (!holding || !(share_now > held)) {
            holding = true;
            held = share_now;
            return held;
        }
        if (dt > 0.0f) {
            const float h = share_now - (share_now - held) * std::exp(-(rate * dt));
            held = share_now - h > kSnap ? h : share_now;
        }
        return held;
    }

    static void apply(std::span<float, 3> out, float share_now, float held_now) {
        if (!(held_now < share_now)) { return; }
        const float k = held_now / share_now;
        for (float& i : out) {
            i = i * k;
        }
    }
};

inline float shakeStrength(float cvar) { return clamp01(cvar); }
}  // namespace camera_action_cam
