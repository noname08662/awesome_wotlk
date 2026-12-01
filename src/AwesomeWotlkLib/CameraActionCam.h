#pragma once

#include <array>
#include <optional>

#include "CameraActionCamCollision.h"
#include "CameraActionCamCommand.h"
#include "CameraActionCamMath.h"
#include "CameraActionCamPitch.h"
#include "CameraActionCamSmoothing.h"
#include "CameraActionCamTarget.h"
#include "CameraActionCamZoom.h"

namespace camera_action_cam {
struct CameraState {
    using Vec = std::array<float, 3>;

    const void* owner = nullptr;
    float pitch = 0.0f;
    std::optional<float> view_target;
    std::optional<float> seat_distance;
    ZoomSpring zoom_spring;
    DynamicPitch dynamic_pitch;
    OverShoulder over_shoulder;
    TargetFocus target_focus;
    HeadMovement head_movement;

    // this frame's CollideCameraWithWorld to GetCameraPosition
    std::optional<Vec> shoulder_shift;
    std::optional<Vec> shoulder_ray;
    std::optional<Vec> motion_shift;
    float collide_from = 0.0f;
    float wall_distance = 0.0f;
    SweepShareHold arm_hold;  // the spring arm's held share (not retail)

    // this frame's GetCameraPosition to the facing
    std::optional<Vec> position_shift;
    SweepShareHold sweep_hold;  // the sweep's held share (not retail)
    std::optional<Vec> look_at;

    PivotHeightLag pivot_lag;
    // UpdateTargetSmoothing's end to UpdateTargetHeight, while the lag is nonzero
    std::optional<HeightLagWindow> height_lag_window;
};

// one camera drives CalcTargetCamera at a time; another one starts from a zeroed state
class States {
public:
    CameraState& of(const void* camera) {
        if (state_.owner != camera) { state_ = CameraState{.owner = camera}; }
        return state_;
    }

    CameraState* find(const void* camera) { return state_.owner == camera ? &state_ : nullptr; }

    void reset() { state_ = CameraState{}; }

private:
    CameraState state_;
};
}  // namespace camera_action_cam
