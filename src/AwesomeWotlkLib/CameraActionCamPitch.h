#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <optional>

#include "CameraActionCamMath.h"

namespace camera_action_cam {
inline bool isDynamicPitchEnabled(
    float dynamic_pitch, float desired_distance, uint32_t view_index, bool keep_centered) {
    return !keep_centered && dynamic_pitch != 0.0f && isThirdPerson(desired_distance, view_index);
}

inline float clampedPitchStep(float current, float delta, float target_offset, float vehicle_pitch) {
    const float engine = (std::fabs(target_offset) >= 0.001f ? target_offset : 0.0f) - vehicle_pitch;
    const float total = delta + target_offset - vehicle_pitch;
    const float wanted =
        std::fabs(total) < 0.001f ? 0.0f : std::clamp(current + total, -kPitchLimit, kPitchLimit) - current;
    return wanted - engine;
}

struct DynamicPitch {
    // fov_pad's value that has offset() measure where the feet are before it chases
    static constexpr float kPadMeasure = 2.0f;

    struct StateInput {
        bool enabled;        // isDynamicPitchEnabled
        bool over_shoulder;  // isOverShoulderEnabled
        bool within_cutoff;  // zoom target < test_cameraDynamicPitchSmartPivotCutoffDist
        bool mounted;
        float pitch;             // UpdateTargetFacing's, without the pivot delta
        float pitch_delta;       // the smart pivot's (3.3.5a target_offset_)
        float desired_distance;  // the zoom target
    };

    struct OffsetInput {
        bool enabled;
        bool can_fly;
        float base_pad;    // test_cameraDynamicPitchBaseFovPad
        float flying_pad;  // test_cameraDynamicPitchBaseFovPadFlying
        float down_scale;  // test_cameraDynamicPitchBaseFovPadDownScale
        float fov;         // 0.3 * fov is half the vertical view
        float distance;    // the zoom target (distance_ while telescoping)
        float forward_x;   // the camera's world forward
        float forward_y;
        float forward_z;
        float height;  // the collided look height above the target: look target - height is the feet
        float pitch;   // as StateInput::pitch
    };

    float fov_pad_target = 1.0f;
    Chaser weight;
    Chaser fov_pad{.value = kPadMeasure};
    bool pull_in = false;  // cleared only by the snap

    // retail UpdateDynamicPitchFovPad: the share of half the view to keep the feet below center
    void updateFovPadTarget(bool can_fly, float base_pad, float flying_pad) {
        fov_pad_target = can_fly ? flying_pad : base_pad;
    }

    [[nodiscard]]
    bool idle(bool enabled) const {
        return !enabled && std::fabs(weight.value) < kNonZero;
    }

    [[nodiscard]]
    bool active() const {
        return std::fabs(weight.value) >= kNonZero;
    }

    // retail UpdateDynamicPitchState on the zoom spring's distance: the pull-in, then the snap back to the zoom target
    // once it ends (the early exits leave pull_in set, so a later frame snaps). True when it wrote distance
    bool updateState(const StateInput& in, Chaser& distance, float dt) {
        if (idle(in.enabled)) {
            fov_pad = Chaser{kPadMeasure};
            return false;
        }
        weight.chase(in.enabled && fov_pad_target > 0.0f && fov_pad_target < 1.0f ? 1.0f : 0.0f, 20.0f, dt);
        if (!active()) {
            fov_pad = Chaser{kPadMeasure};
            return false;
        }
        if (std::fabs(in.pitch_delta) >= 0.001f) { return false; }
        const float pitch = in.pitch_delta + in.pitch;
        if (in.within_cutoff && in.over_shoulder && pitch < 0.0f && !in.mounted) {
            // all the way in (1 yard) at 70 degrees up
            const float up = std::clamp(pitch * -0.81851113f, 0.0f, 1.0f);
            const float keep = (1.0f - up) * (1.0f - up);
            distance = Chaser{keep * in.desired_distance + (1.0f - keep)};
            pull_in = true;
            return true;
        }
        if (!pull_in) { return false; }
        pull_in = false;
        distance = Chaser{in.desired_distance};
        return true;
    }

    // retail CalcDynamicPitchOffset: the pitch to add, > 0 down
    float offset(const OffsetInput& in, float dt) {
        bool settled = false;
        if (in.enabled) {
            settled = std::fabs(fov_pad.value - fov_pad_target) < 9.5367432e-7f;
            updateFovPadTarget(in.can_fly, in.base_pad, in.flying_pad);
        }
        if (!active()) { return 0.0f; }
        if (fov_pad_target < 0.0f) { fov_pad_target = 1.0f; }

        constexpr float kSlack = 0.08726646f;  // 5 degrees
        const float half_view = in.fov * 0.3f;
        // the camera to the feet
        const float feet =
            vectorPitch(in.distance * in.forward_x, in.distance * in.forward_y, in.distance * in.forward_z - in.height);
        if (std::fabs(fov_pad.value - kPadMeasure) < kNonZero) {
            fov_pad.value = feet <= half_view + in.pitch ? ((half_view + in.pitch) - feet) / half_view : 0.0f;
        }
        if (settled && std::fabs(fov_pad_target - fov_pad.value) < dt + dt) {
            fov_pad.value = fov_pad_target;
            fov_pad.velocity = 0.0f;
        } else {
            fov_pad.chase(fov_pad_target, 12.0f, dt);
        }

        // how far the feet sit below the pad's spot (< 0 above it), at most 5 degrees down
        const float wanted = (1.0f - fov_pad.value) * half_view + (in.pitch + kSlack);
        const float lift = feet < wanted ? (feet - wanted) + kSlack : kSlack;
        // looking down blends toward down_scale of it, looking up fades it out
        float down = std::clamp(in.down_scale, 0.0f, 0.9f) * lift;
        float range = kPitchLimit;
        if (in.pitch < 0.0f) {
            range = -kPitchLimit;
            down = 0.0f;
        }
        const float t = std::clamp(in.pitch / range, 0.0f, 1.0f);
        const float level = (1.0f - t) * (1.0f - t);
        return ((1.0f - level) * down + level * lift) * weight.value;
    }
};

// retail's focus gates past the cvars
inline bool isTargetFocusAllowed(float desired_distance, uint32_t view_index) {
    return isThirdPerson(desired_distance, view_index);
}

struct TargetFocus {
    struct Input {
        uint64_t guid;                  // 0 without one; counted even when found is false
        bool found;                     // the object exists (and, as the locked target, can be attacked)
        std::array<float, 3> point;     // its position, z raised by 0.6 of its height
        std::array<float, 3> pivot;     // the camera's target position
        std::array<float, 3> look_at;   // the collided look target
        std::array<float, 3> position;  // the camera's
        float distance;                 // distance_
        float fov;                      // target fov included
        float strength_pitch;           // the kind's strength cvars, clamped to 0..1 here
        float strength_yaw;
    };

    Chaser2 angles;  // (pitch, yaw) added to the facing
    uint64_t guid = 0;
    bool active = false;
    bool blending = false;  // the angles ease after a guid change

    // nothing to do and nothing applied
    [[nodiscard]]
    bool idle(bool found) const {
        return !active && !found;
    }

    // the forward to face, if any; rows is the frame's facing (forward, left, up)
    std::optional<Direction> update(const Input& in, const float (&rows)[3][3], float dt) {
        if (idle(in.found)) { return std::nullopt; }
        const Euler now = eulerAngles(rows);
        std::array<float, 2> target{};
        if (in.found) {
            active = true;
            float dx = in.point[0] - in.look_at[0];
            float dy = in.point[1] - in.look_at[1];
            float dz = in.point[2] - in.look_at[2];
            const float heading = std::atan2(dy, dx);
            const float bearing = (heading >= 0.0f ? 0.0f : 1.0f) * 6.2831855f + heading;

            const float px = in.point[0] - in.pivot[0];
            const float py = in.point[1] - in.pivot[1];
            const float pz = in.point[2] - in.pivot[2];
            const float range = std::sqrt((py * py + px * px) + pz * pz);
            float near_weight = 1.0f;
            if (range > 50.0f) { near_weight = 1.0f - clamp01((range - 50.0f) * 0.033333335f); }
            float weight = 1.0f - clamp01((std::fabs(normalizeAnglePi(bearing - now.yaw)) - 1.0471976f) * 0.47746482f);
            if (now.pitch > 0.52359879f) { weight = weight * (1.0f - clamp01((now.pitch - 0.52359879f) * 0.9878583f)); }
            const float scaled = in.distance * 1.5f;
            const float reach = scaled > 5.0f ? scaled : 5.0f;
            weight = weight * near_weight;

            if ((dx * dx + dy * dy) + dz * dz > reach * reach) {
                const float s = 1.0f / std::sqrt((dx * dx + dy * dy) + dz * dz) * reach;
                dx = s * dx;
                dy = s * dy;
                dz = s * dz;
            }
            float ax = (dx + in.look_at[0]) - in.position[0];
            float ay = (dy + in.look_at[1]) - in.position[1];
            float az = (dz + in.look_at[2]) - in.position[2];
            // retail returns with only the active bit set
            if (!((ay * ay + ax * ax) + az * az >= 0.1f)) { return std::nullopt; }
            const float inv = 1.0f / std::sqrt((ax * ax + ay * ay) + az * az);
            ax = inv * ax;
            ay = inv * ay;
            az = inv * az;
            float aim_rows[3][3];
            forwardMatrix(aim_rows, ax, ay, az);
            const Euler aim = eulerAngles(aim_rows);

            const float pitch_step = normalizeAnglePi(aim.pitch - now.pitch) * (clamp01(in.strength_pitch) * weight);
            float yaw_step = normalizeAnglePi(aim.yaw - now.yaw) * (clamp01(in.strength_yaw) * weight);
            const float pitch_abs = std::fabs(pitch_step);
            float yaw_abs = std::fabs(yaw_step);
            const float pitch_sign = sign(pitch_step);
            const float yaw_sign = sign(yaw_step);
            // past 20 degrees the yaw step grows at 0.3
            if (yaw_abs > 0.34906584f) {
                yaw_abs = (yaw_abs - 0.34906584f) * 0.3f + 0.34906584f;
                yaw_step = yaw_abs * yaw_sign;
            }
            float pitch = pitch_step + now.pitch;
            float yaw = yaw_step + now.yaw;
            const float yaw_cap = in.fov * 0.25f;
            const float pitch_cap = in.fov * 0.15f;
            if (pitch_abs > pitch_cap) { pitch = pitch - (pitch_abs - pitch_cap) * pitch_sign; }
            if (yaw_abs > yaw_cap) { yaw = yaw - (yaw_abs - yaw_cap) * yaw_sign; }
            target[0] = pitch - now.pitch;
            target[1] = yaw - now.yaw;
        }

        if (in.guid != guid) {
            blending = true;
            guid = in.guid;
        }
        if (!blending) {
            angles = Chaser2{.value = {target[0], target[1]}};
        } else {
            angles.chase(target, in.found ? 20.0f : 15.0f, dt);
            if (!(std::fabs(target[0] - angles.value[0]) >= 0.0017453292f) &&
                !(std::fabs(target[1] - angles.value[1]) >= 0.0017453292f)) {
                blending = false;
            }
        }
        if (std::fabs(angles.value[0]) >= kNonZero || std::fabs(angles.value[1]) >= kNonZero) {
            return eulerForward(now.yaw + angles.value[1], angles.value[0] + now.pitch);
        }
        if (!in.found) {
            active = false;
            blending = false;
        }
        return std::nullopt;
    }
};

// 3.3.5a CalcTargetCamera's fade distances (0x00A1E308, 0x00A1E344), which a vehicle with VehicleRec flag 0x80000
// replaces with its own
inline constexpr float kStockFadeStart = std::bit_cast<float>(0x3FEA6E99u);  // 1.8315002
inline constexpr float kStockFadeEnd = std::bit_cast<float>(0x3B360B61u);    // 1/360

// retail's fade start, 0.05 inside the zoom knee, where 3.3.5a has a flat 1.8315
inline float retailFadeStart(float knee) { return knee - 0.05f; }

// retail CalcTargetCamera's fade start with the shoulder on: 0.1 while level or looking down (only a camera inside the
// character fades it), growing to 2.5 times base from 60 to 88 degrees up; base is retail's start or a vehicle's
inline float overShoulderFadeStart(float base, float pitch) {
    const float t = clamp01((pitch - -1.0471976f) * -2.046278f);
    return base * 2.5f * t + (1.0f - t) * 0.1f;
}

inline bool holdsTargetOffset(bool easing, int32_t smooth_style) { return !easing && smooth_style == 0; }

inline bool keepsTargetOffsetEase(bool easing, float ease_target, float offset) {
    return easing && std::fabs(ease_target - offset) < 0.001f;
}
}  // namespace camera_action_cam
