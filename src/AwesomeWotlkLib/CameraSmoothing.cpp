#include <algorithm>
#include <cstdint>
#include <iterator>
#include <optional>

#include "CameraActionCamSmoothing.h"
#include "CameraPort.h"
#include "CameraSettings.h"

#include "include/Camera/CGCamera.h"
#include "include/M2/CM2Model.h"
#include "include/M2/M2Enums.h"
#include "include/Movement/MovementEnums.h"
#include "include/ObjectManager/CGUnit_C.h"
#include "include/ObjectManager/ObjectManager.h"
#include "include/UI/CGBarberShop.h"
#include "include/World/FrameTime.h"

namespace camera {
namespace {
std::optional<float> headMovementRadius(const CGCamera* camera, CGUnit_C* unit) {
    const Settings& s = *kSettings;
    const float strength = s.head_strength;
    const bool telescope = camera->isTelescope();
    const bool barber = barber_shop::enabled != 0;
    const bool keep_centered = s.keepCentered();
    if (telescope || barber || strength <= 0.0f || keep_centered) { return std::nullopt; }
    const float radius = unit->selectionRadius();
    const bool active = camera_action_cam::HeadMovement::isActive({
        .telescope = telescope,
        .barber_shop = barber,
        .on_taxi = unit->isOnTaxi(),
        .keep_centered = keep_centered,
        .strength = strength,
        .range_scale = s.head_range_scale,
        .radius = radius,
        .distance = camera->distance_,
    });
    return active ? std::optional(radius) : std::nullopt;
}

bool followHead(CGCamera* camera, CGObject_C* target, camera_action_cam::HeadMovement& head, float pivot_lag) {
    CGUnit_C* unit = target->as<CGUnit_C, eTypemaskUnit>();
    if (unit == nullptr || target->getGuid() != object_mgr::getPlayerGuid() || !headMovementRadius(camera, unit)) {
        return false;
    }
    CM2Model* model = target->world_model_;
    CM2Model* stand = unit->getObjectModel();
    if (model == nullptr || stand == nullptr || model->isLoaded(0, 0) == 0 || stand->isLoaded(0, 0) == 0) {
        return true;
    }
    const uint32_t top_id = model->hasAttachment(eAttachHeadTop) != 0 ? eAttachHeadTop : eAttachHelm;
    camera_action_cam::HeadMovement::Head in{
        .has_top = model->hasAttachment(top_id) != 0,
        .top = {},
        .has_breath = model->hasAttachment(eAttachBreath) != 0,
        .breath = {},
        .origin = {},
        .height = pivot_lag != 0.0f ? camera->height_ + pivot_lag : camera->height_,
    };
    Vec3f p;
    if (in.has_top) {
        model->getAttachmentWorldPosition(&p, top_id);
        std::ranges::copy(p.data, std::ranges::begin(in.top));
    }
    if (in.has_breath) {
        model->getAttachmentWorldPosition(&p, eAttachBreath);
        std::ranges::copy(p.data, std::ranges::begin(in.breath));
    }
    if (in.has_top || in.has_breath) {
        stand->getWorldPosition(&p);
        std::ranges::copy(p.data, std::ranges::begin(in.origin));
    }
    head.follow(in);
    return true;
}

void closeHeightLagWindow(CGCamera* camera, camera_action_cam::CameraState& state) {
    if (!state.height_lag_window) { return; }
    state.height_lag_window->close(camera->height_, camera->smooth_height_.target, camera->smooth_height_.start_value,
        camera->smooth_height_.start_time_ms);
    state.height_lag_window.reset();
}

void updatePivotLag(CGCamera* camera, CGObject_C* target, bool head_active, camera_action_cam::CameraState& state) {
    using camera_action_cam::PivotHeightLag;
    const Settings& s = *kSettings;
    const bool keep_centered = s.keepCentered();
    const bool reduce_movement = s.reduceMovement();
    const int32_t z_smooth = s.z_smooth;
    const bool telescope = camera->isTelescope();
    const bool barber = barber_shop::enabled != 0;
    bool allows = true;
    CGUnit_C* unit = target->as<CGUnit_C, eTypemaskUnit>();
    if (unit != nullptr && !keep_centered && reduce_movement && z_smooth != 0 && !telescope && !barber) {
        const CUnitMovement* movement = unit->movement_ptr_;
        const uint32_t flags = movement->move_flags_;
        allows = PivotHeightLag::allows({
            .swimming = (flags & eMovementflagSwimming) != 0,
            .flying = (flags & eMovementflagFlying) != 0,
            .falling = (flags & eMovementflagFalling) != 0,
            .slow_fall = (flags & eMovementflagSafeFall) != 0,
            .on_taxi = unit->isOnTaxi(),
            .on_spline = movement->spline_ != nullptr,
            .fall_time_ms = PivotHeightLag::fallTime((flags & eMovementflagFalling) != 0, movement->fall_time_ms_),
            .fall_velocity = movement->fall_velocity_,
        });
    }
    Vec3f position;
    target->getPosition(position);
    state.pivot_lag.update({
        .keep_centered = keep_centered,
        .reduce_movement = reduce_movement,
        .z_smooth = z_smooth,
        .telescope = telescope,
        .barber_shop = barber,
        .movement_allows = allows,
        .position = {position.x, position.y, position.z},
        .distance = camera->distance_,
        .desired_distance = camera->smooth_distance_.target,
        .head_movement_active = head_active,
        .dt = frame_time::tick_time_sec,
    });
}

// retail's FinishLoadingTarget also resets the head target, reads the head dead zone and, outside the barbershop,
// updates the dynamic pitch fov pad
HOOKKIT_BIND(CGCamera::finishLoadingTarget_hook, [](CGCamera* self, CGObject_C* target) -> int32_t {
    const int32_t loaded = self->finishLoadingTarget(target);
    if (loaded == 0) { return loaded; }
    const Settings& s = *kSettings;
    camera_action_cam::CameraState& state = kStates->of(self);
    state.head_movement.reset(s.head_dead_zone);
    if (barber_shop::enabled == 0) {
        CGUnit_C* unit = target->as<CGUnit_C, eTypemaskUnit>();
        state.dynamic_pitch.updateFovPadTarget(unit != nullptr && unit->getCanFly() != 0, s.fov_pad, s.fov_pad_flying);
    }
    return loaded;
});

// retail runs the head block before UpdateTargetSmoothing and the pivot height lag after it; the lag then joins
// CalcTargetCamera's height reads until UpdateTargetHeight (HeightLagWindow). A window still open here is from a
// CalcTargetCamera that never got there
HOOKKIT_BIND(CGCamera::updateTargetSmoothing_hook, [](CGCamera* self, CGObject_C* target, uint32_t time) {
    camera_action_cam::CameraState& state = kStates->of(self);
    closeHeightLagWindow(self, state);
    const bool head_active = followHead(self, target, state.head_movement, state.pivot_lag.lag);
    const float height = self->height_;
    smoothTarget(self, target, time, state);
    if (head_active) { state.head_movement.rideHeight(height, self->height_); }
    updatePivotLag(self, target, head_active, state);
    if (state.pivot_lag.lag != 0.0f) {
        state.height_lag_window = camera_action_cam::HeightLagWindow::open(state.pivot_lag.lag, self->height_,
            self->smooth_height_.target, self->smooth_height_.start_value, self->smooth_height_.start_time_ms);
    }
});

// CalcTargetCamera's last height step (and FinishLoadingTarget's, with no window open)
HOOKKIT_BIND(CGCamera::updateTargetHeight_hook, [](CGCamera* self, CGObject_C* target, uint32_t time) {
    if (camera_action_cam::CameraState* state = kStates->find(self)) { closeHeightLagWindow(self, *state); }
    self->updateTargetHeight(target, time);
});

// retail's SetTarget's pivot lag reset on a new target guid (the lag drops) and on its target clear (the lag stays)
HOOKKIT_BIND(CGCamera::setTarget_hook, [](CGCamera* self, CGObject_C* target, int32_t free_look) {
    if (camera_action_cam::CameraState* state = kStates->find(self)) {
        closeHeightLagWindow(self, *state);
        if (target == nullptr) {
            state->pivot_lag.clearTarget(self->target_position_.data, self->distance_);
        } else if (target->getGuid() != self->target_guid_) {
            state->pivot_lag.retarget(self->target_position_.data, self->distance_);
        }
    }
    self->setTarget(target, free_look);
});
}  // namespace

void updateHeadMovement(CGCamera* camera, CGUnit_C* unit, camera_action_cam::HeadMovement& head) {
    using camera_action_cam::HeadMovement;
    const Settings& s = *kSettings;
    const bool moving = (camera->state_ & CGCamera::eStateMoving) != 0;
    const float desired_distance = camera->smooth_distance_.target;
    const std::optional<float> radius = headMovementRadius(camera, unit);
    float strength = 0.0f;
    if (radius) {
        strength = HeadMovement::strength({
            .barber_shop = barber_shop::enabled != 0,
            .moving = moving,
            .falling = (unit->movement_ptr_->move_flags_ & eMovementflagFalling) != 0,
            .mounted = unit->hasMountInStandBox(),
            .radius = *radius,
            .distance = camera->distance_,
            .desired_distance = desired_distance,
            .strength = s.head_strength,
            .range_scale = s.head_range_scale,
            .standing_strength = s.head_standing_strength,
            .moving_strength = s.head_moving_strength,
        });
    }
    const float rate = HeadMovement::dampRate(
        desired_distance, moving, s.head_standing_damp_rate, s.head_moving_damp_rate, s.head_first_person_damp_rate);
    head.updateOffset(radius.has_value(), strength, rate, frame_time::tick_time_sec);
}

void initializeSmoothing(hookkit::HookTransaction& tx) {
    tx.attach(CGCamera::finishLoadingTarget_hook{}, CGCamera::updateTargetSmoothing_hook{},
        CGCamera::updateTargetHeight_hook{}, CGCamera::setTarget_hook{});
}
}  // namespace camera
