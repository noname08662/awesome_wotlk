#pragma once

#include <hookkit/accessor.h>

#include "CameraActionCamCollision.h"
#include "CameraActionCamPitch.h"
#include "Extensions.h"

#include "include/Camera/CGCamera.h"

namespace camera {
// the ActionCam port's cvars, retail's names (test_ ones are retail's experimental set)
struct Settings {
    const float& head_strength;
    const float& head_range_scale;
    const float& head_moving_strength;
    const float& head_standing_strength;
    const float& head_moving_damp_rate;
    const float& head_standing_damp_rate;
    const float& head_first_person_damp_rate;
    const float& head_dead_zone;
    const float& dynamic_pitch;
    const float& fov_pad;
    const float& fov_pad_flying;
    const float& fov_pad_down_scale;
    const float& smart_pivot_cutoff;
    const float& over_shoulder;
    const int& focus_enemy;
    const float& focus_enemy_pitch;
    const float& focus_enemy_yaw;
    const int& focus_interact;
    const float& focus_interact_pitch;
    const float& focus_interact_yaw;
    const float& distance_rate_mult;
    const int& keep_centered;
    const int& reduce_movement;
    const int& z_smooth;
    const float& shake_strength;
    const int& zoom_spring;
    const float& collision_recovery;

    [[nodiscard]]
    bool keepCentered() const {
        return keep_centered != 0;
    }

    [[nodiscard]]
    bool reduceMovement() const {
        return reduce_movement != 0;
    }

    [[nodiscard]]
    bool isDynamicPitchEnabled(const CGCamera* camera) const {
        return camera_action_cam::isDynamicPitchEnabled(
            dynamic_pitch, camera->smooth_distance_.target, camera->view_index_, keepCentered());
    }

    [[nodiscard]]
    bool isOverShoulderRequested() const {
        return camera_action_cam::isOverShoulderRequested(over_shoulder, keepCentered(), reduceMovement());
    }

    [[nodiscard]]
    bool isOverShoulderEnabled(const CGCamera* camera) const {
        return camera_action_cam::isOverShoulderEnabled(
            over_shoulder, camera->smooth_distance_.target, camera->view_index_, keepCentered(), reduceMovement());
    }

    // retail's IsWithinSmartPivotCutoff
    [[nodiscard]]
    bool isWithinSmartPivotCutoff(const CGCamera* camera) const {
        return smart_pivot_cutoff > camera->smooth_distance_.target;
    }

    static void registerCvars(extensions::console::CVarRegistry& cvars) {
        constexpr float kInv360 = 1.0f / 360.0f;
        const auto real = [&](const char* name, float init, float min, float max, const char* desc = nullptr) {
            cvars.add<float>({.name = name, .desc = desc, .init = init, .min{min}, .max{max}, .fmt = "%g"});
        };
        const auto unbounded = [&](const char* name, float init, const char* desc = nullptr) {
            cvars.add<float>({.name = name, .desc = desc, .init = init, .fmt = "%g"});
        };
        const auto boolean = [&](const char* name, int init, const char* desc = nullptr) {
            cvars.add<int>({.name = name, .desc = desc, .init = init, .min{0}, .max{1}});
        };

        unbounded("test_cameraHeadMovementStrength", 0.0f);
        real("test_cameraHeadMovementRangeScale", 5.0f, 0.0f, 50.0f);
        unbounded("test_cameraHeadMovementMovingStrength", 0.5f);
        unbounded("test_cameraHeadMovementStandingStrength", 0.3f);
        real("test_cameraHeadMovementMovingDampRate", 10.0f, kInv360, 50.0f);
        real("test_cameraHeadMovementStandingDampRate", 10.0f, kInv360, 50.0f);
        real("test_cameraHeadMovementFirstPersonDampRate", 20.0f, kInv360, 50.0f);
        real("test_cameraHeadMovementDeadZone", 0.015f, 0.0f, 50.0f);
        unbounded("test_cameraDynamicPitch", 0.0f,
            "Adjust camera pitch according to zoom distance for a more cinematic view");
        real("test_cameraDynamicPitchBaseFovPad", 0.4f, 0.0f, 1.0f, "Fraction of screen height to keep feet below");
        real("test_cameraDynamicPitchBaseFovPadFlying", 0.75f, 0.0f, 1.0f,
            "Fraction of screen height to keep character below when able to fly");
        real("test_cameraDynamicPitchBaseFovPadDownScale", 0.25f, 0.0f, 1.0f,
            "Strength of dynamic pitch when looking down");
        real("test_cameraDynamicPitchSmartPivotCutoffDist", 10.0f, 0.0f, 50.0f,
            "Dynamic pitch disables Smart Pivot within this camera distance");
        unbounded("test_cameraOverShoulder", 0.0f);
        boolean("test_cameraTargetFocusEnemyEnable", 0);
        unbounded("test_cameraTargetFocusEnemyStrengthPitch", 0.4f);
        unbounded("test_cameraTargetFocusEnemyStrengthYaw", 0.5f);
        boolean("test_cameraTargetFocusInteractEnable", 0);
        unbounded("test_cameraTargetFocusInteractStrengthPitch", 0.75f);
        unbounded("test_cameraTargetFocusInteractStrengthYaw", 1.0f);
        real("cameraDistanceRateMult", 1.0f, kInv360, 50.0f);
        // retail's motion sickness pair
        boolean("CameraKeepCharacterCentered", 1,
            "Motion sickness control to keep character's head at center of screen to act as motion reference point. "
            "Can override other cvar settings.");
        boolean("CameraReduceUnexpectedMovement", 0,
            "Motion sickness control to reduce camera movement without player input. Can override other cvar "
            "settings.");
        // no range check, as in retail
        cvars.add<int>({
            .name = "cameraZSmooth",
            .desc = "Smooths camera vertical movement. 1 = only while moving, 2 = also while standing still",
            .init = 1
        });
        real("ShakeStrengthCamera", 1.0f, 0.0f, 1.0f,
            "Motion sickness control for how much effects can shake the camera");
        boolean("cameraZoomSpring", 1, "Move the camera distance with the retail zoom spring");
        // not retail: the spring arm and both SweepShareHolds (CameraActionCamCollision.h), 0 = retail's carry and
        // sweep
        real("cameraCollisionOffsetRecovery", 2.0f, 0.0f, 50.0f,
            "Above 0, a wall pulls the camera in along its line to the shoulder instead of sideways, and the shoulder "
            "comes back out at this rate per second (0 = retail)");
    }

    // registerCvars must have run
    static Settings make() {
        const auto& cvars = *extensions::console::kCvarRegistry;
        return Settings{
            .head_strength = cvars.ref<float>("test_cameraHeadMovementStrength"),
            .head_range_scale = cvars.ref<float>("test_cameraHeadMovementRangeScale"),
            .head_moving_strength = cvars.ref<float>("test_cameraHeadMovementMovingStrength"),
            .head_standing_strength = cvars.ref<float>("test_cameraHeadMovementStandingStrength"),
            .head_moving_damp_rate = cvars.ref<float>("test_cameraHeadMovementMovingDampRate"),
            .head_standing_damp_rate = cvars.ref<float>("test_cameraHeadMovementStandingDampRate"),
            .head_first_person_damp_rate = cvars.ref<float>("test_cameraHeadMovementFirstPersonDampRate"),
            .head_dead_zone = cvars.ref<float>("test_cameraHeadMovementDeadZone"),
            .dynamic_pitch = cvars.ref<float>("test_cameraDynamicPitch"),
            .fov_pad = cvars.ref<float>("test_cameraDynamicPitchBaseFovPad"),
            .fov_pad_flying = cvars.ref<float>("test_cameraDynamicPitchBaseFovPadFlying"),
            .fov_pad_down_scale = cvars.ref<float>("test_cameraDynamicPitchBaseFovPadDownScale"),
            .smart_pivot_cutoff = cvars.ref<float>("test_cameraDynamicPitchSmartPivotCutoffDist"),
            .over_shoulder = cvars.ref<float>("test_cameraOverShoulder"),
            .focus_enemy = cvars.ref<int>("test_cameraTargetFocusEnemyEnable"),
            .focus_enemy_pitch = cvars.ref<float>("test_cameraTargetFocusEnemyStrengthPitch"),
            .focus_enemy_yaw = cvars.ref<float>("test_cameraTargetFocusEnemyStrengthYaw"),
            .focus_interact = cvars.ref<int>("test_cameraTargetFocusInteractEnable"),
            .focus_interact_pitch = cvars.ref<float>("test_cameraTargetFocusInteractStrengthPitch"),
            .focus_interact_yaw = cvars.ref<float>("test_cameraTargetFocusInteractStrengthYaw"),
            .distance_rate_mult = cvars.ref<float>("cameraDistanceRateMult"),
            .keep_centered = cvars.ref<int>("CameraKeepCharacterCentered"),
            .reduce_movement = cvars.ref<int>("CameraReduceUnexpectedMovement"),
            .z_smooth = cvars.ref<int>("cameraZSmooth"),
            .shake_strength = cvars.ref<float>("ShakeStrengthCamera"),
            .zoom_spring = cvars.ref<int>("cameraZoomSpring"),
            .collision_recovery = cvars.ref<float>("cameraCollisionOffsetRecovery"),
        };
    }
};

inline constexpr utils::Accessor<const Settings, struct SettingsTag, Settings::make> kSettings;
}  // namespace camera
