#include <cstdint>
#include <optional>

#include "CameraActionCamMath.h"
#include "CameraActionCamPitch.h"
#include "CameraActionCamTarget.h"
#include "CameraPort.h"
#include "CameraSettings.h"

#include "include/Camera/CGCamera.h"
#include "include/ObjectManager/CGUnit_C.h"
#include "include/ObjectManager/ObjectManager.h"
#include "include/ObjectManager/ObjectManagerEnums.h"
#include "include/UI/CGBarberShop.h"
#include "include/World/FrameTime.h"

namespace camera {
namespace {
// where every SetFacing path in CalcTargetCamera merges, before UpdateVehiclePitchOffset: the look target gets back the
// bits it had before bumpCameraPosition_call added the position offset, then retail's CalcDynamicPitchOffset and its
// clamped step. The height at [ebp-0x18] includes the pivot lag (HeightLagWindow), which comes off for the feet.
// Replays mov ecx, [esi+0x2E8] (vehicle_pitch_start_time_); eax and edx are kept
HOOKKIT_NAMED_BIND_RAW(dynamicPitch_site, 0x0060765F, 0x00607665) {
    const uintptr_t applyDynamicPitch =
        HOOKKIT_LAMBDA_ADDR([](CGCamera* camera, CGObject_C* target, float height, uint32_t time, Vec3f* look_at) {
            using camera_action_cam::DynamicPitch;
            const Settings& s = *kSettings;
            camera_action_cam::CameraState& state = kStates->of(camera);
            if (state.look_at) {
                *look_at = toVec(*state.look_at);
                state.look_at.reset();
            }
            DynamicPitch& dynamic_pitch = state.dynamic_pitch;
            const bool enabled = s.isDynamicPitchEnabled(camera);
            if (dynamic_pitch.idle(enabled)) { return; }

            CGUnit_C* unit = target->as<CGUnit_C, eTypemaskUnit>();
            Vec3f forward;
            camera->getForwardVector(&forward);
            const DynamicPitch::OffsetInput in{
                .enabled = enabled,
                .can_fly = unit != nullptr && unit->getCanFly() != 0,
                .base_pad = s.fov_pad,
                .flying_pad = s.fov_pad_flying,
                .down_scale = s.fov_pad_down_scale,
                .fov = camera->fov_,
                // retail's zoom target whenever a collision bit is set, which its CollideCameraWithWorld always
                // leaves unless telescoping
                .distance = camera->isTelescope() ? camera->distance_ : camera->smooth_distance_.target,
                .forward_x = forward.x,
                .forward_y = forward.y,
                .forward_z = forward.z,
                .height = state.height_lag_window ? height - state.height_lag_window->lag : height,
                .pitch = state.pitch,
            };
            const float delta = dynamic_pitch.offset(in, frame_time::tick_time_sec);
            if (!dynamic_pitch.active()) { return; }

            if (camera->vehicle_pitch_start_time_ != camera->vehicle_pitch_end_time_) {
                camera->updateVehiclePitchOffset(time);
            }
            auto& rows = camera->matrix_.m;
            const float current = camera_action_cam::vectorPitch(rows[0][0], rows[0][1], rows[0][2]);
            const float step = camera_action_cam::clampedPitchStep(
                current, delta, camera->target_offset_, camera->vehicle_pitch_offset_);
            if (step != 0.0f) { camera_action_cam::rotatePitch(rows, step); }
        });
    constexpr uintptr_t kJmp = dynamicPitch_site::target();
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .scratchReg(Reg::eCx)
        .step(pushRegs(Reg::eAx, Reg::eDx))
        .step(pushLea(Reg::eBp, -0x24))  // look_at
        .step(pushMem(Reg::eBp, 0x0C))   // time
        .step(pushMem(Reg::eBp, -0x18))  // height
        .step(pushMem(Reg::eBp, 0x08))   // target
        .step(pushReg(Reg::eSi))         // this
        .build(applyDynamicPitch, jmpTo(kJmp, popRegs(Reg::eAx, Reg::eDx), movRegMem(Reg::eCx, Reg::eSi, 0x2E8)), 20);
};

// retail's UpdateTargetFocus, on the interact target, else (unless CameraKeepCharacterCentered) on the locked target
// the player can attack. After the vehicle pitch and target_offset_ rotations; replays fld [esi+0x118] (distance_)
HOOKKIT_NAMED_BIND_RAW(targetFocus_site, 0x006076C2, 0x006076C8) {
    const uintptr_t applyTargetFocus =
        HOOKKIT_LAMBDA_ADDR([](CGCamera* camera, const Vec3f* pivot, const Vec3f* look_at) {
            using camera_action_cam::TargetFocus;
            const Settings& s = *kSettings;
            TargetFocus& focus = kStates->of(camera).target_focus;

            guid_t guid = 0;
            CGObject_C* object = nullptr;
            bool interact = false;
            const bool interact_on = s.focus_interact != 0;
            const bool enemy_on = !s.keepCentered() && s.focus_enemy != 0;
            guid_t player_guid = 0;
            CGUnit_C* player = nullptr;
            if (interact_on || enemy_on) {
                player_guid = object_mgr::getPlayerGuid();
                player = object_mgr::get<CGUnit_C>(player_guid, eTypemaskPlayer);
            }
            if (player != nullptr) {
                const bool allowed =
                    camera_action_cam::isTargetFocusAllowed(camera->smooth_distance_.target, camera->view_index_);
                const guid_t npc = object_mgr::getInteractTargetGuid();
                const guid_t locked = object_mgr::getTargetGuid();
                if (interact_on && allowed && npc != 0) {
                    guid = npc;
                    interact = true;
                    object = object_mgr::get<CGObject_C>(npc, eTypemaskObject);
                } else if (enemy_on && allowed && player_guid != locked && locked != 0) {
                    guid = locked;
                    auto* unit = object_mgr::get<CGUnit_C>(locked, eTypemaskUnit);
                    if (unit != nullptr && player->canAttackAny(unit)) { object = unit; }
                }
            }
            if (focus.idle(object != nullptr)) { return; }

            TargetFocus::Input in{
                .guid = guid,
                .found = object != nullptr,
                .point = {},
                .pivot = {pivot->x, pivot->y, pivot->z},
                .look_at = {look_at->x, look_at->y, look_at->z},
                .position = {camera->pos_.x, camera->pos_.y, camera->pos_.z},
                .distance = camera->distance_,
                .fov = static_cast<float>(camera->getFov()),
                .strength_pitch = interact ? s.focus_interact_pitch : s.focus_enemy_pitch,
                .strength_yaw = interact ? s.focus_interact_yaw : s.focus_enemy_yaw,
            };
            if (object != nullptr) {
                Vec3f position;
                object->getPosition(position);
                in.point[0] = position.x;
                in.point[1] = position.y;
                in.point[2] = position.z + focusHeight(object) * 0.6f;
            }
            const std::optional<camera_action_cam::Direction> forward =
                focus.update(in, camera->matrix_.m, frame_time::tick_time_sec);
            if (!forward) { return; }
            const Vec3f facing{forward->x, forward->y, forward->z};
            camera->setFacing(&facing);
        });
    constexpr uintptr_t kJmp = targetFocus_site::target();
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .scratchReg(Reg::eCx)
        .step(pushRegs(Reg::eAx, Reg::eCx, Reg::eDx))
        .step(pushLea(Reg::eBp, -0x24))  // look_at
        .step(pushLea(Reg::eBp, -0x34))  // pivot
        .step(pushReg(Reg::eSi))         // this
        .build(applyTargetFocus, jmpTo(kJmp, popRegs(Reg::eAx, Reg::eCx, Reg::eDx), fldMem(Reg::eSi, 0x118)), 12);
};

// retail's fade start with the shoulder on. 0 when it replaced the engine's: that path skips the barbershop's third and
// the steep look-up divide, as retail's shoulder branch does, to the near clip subtraction at 0x0060794A
HOOKKIT_NAMED_BIND_RAW(overShoulderFade_site, 0x006078E9, {"jmpback", 0x006078F0}, {"skip", 0x0060794A}) {
    const uintptr_t applyOverShoulderFade = HOOKKIT_LAMBDA_ADDR(
        [](CGCamera* camera, CGObject_C* target, float* fade_start, const float* fade_end) -> int32_t {
            if (!kSettings->isOverShoulderEnabled(camera)) { return 1; }
            float base = *fade_start;
            if (base == camera_action_cam::kStockFadeStart && *fade_end == camera_action_cam::kStockFadeEnd) {
                base = camera_action_cam::retailFadeStart(camera_action_cam::zoomKnee(targetSelectionRadius(target)));
            }
            *fade_start = camera_action_cam::overShoulderFadeStart(base, camera->pitch_);
            return 0;
        });
    constexpr uintptr_t kJmpback = overShoulderFade_site::target("jmpback");
    constexpr uintptr_t kSkip = overShoulderFade_site::target("skip");
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .scratchReg(Reg::eCx)
        .step(fstpMem(Reg::eBp, -0x04))
        .step(pushRegs(Reg::eAx, Reg::eCx, Reg::eDx))
        .step(pushLea(Reg::eBp, -0x28))  // fade end
        .step(pushLea(Reg::eBp, -0x04))  // fade start
        .step(pushMem(Reg::eBp, 0x08))   // target
        .step(pushReg(Reg::eSi))         // this
        .build(applyOverShoulderFade,
            branchOnResult(jmpTo(kJmpback, fldMem(Reg::eBp, -0x04), cmpAbsImm8(&barber_shop::enabled, 0)),
                jmpTo(kSkip, fldMem(Reg::eBp, -0x04), fldMem(Reg::eBp, -0x08)), popRegs(Reg::eAx, Reg::eCx, Reg::eDx)),
            16);
};

HOOKKIT_BIND(CGCamera::canSmoothTargetFacing_hook, [](CGCamera* self, CGObject_C* target) -> uint32_t {
    const Settings& s = *kSettings;
    const uint32_t result =
        s.isDynamicPitchEnabled(self) && s.isWithinSmartPivotCutoff(self) ? 0 : self->canSmoothTargetFacing(target);
    return result;
});

HOOKKIT_BIND(CGCamera::canSmoothTarget_hook, [](CGCamera* self) -> int32_t {
    const int32_t style = CGCamera::smooth_style_cvar->int_value_;
    const bool held =
        camera_action_cam::holdsTargetOffset((self->state_ & CGCamera::eStateSmoothTargetOffset) != 0, style);
    const int32_t result = held ? 0 : self->canSmoothTarget();
    return result;
});

HOOKKIT_BIND(CGCamera::setDesiredTargetOffset_hook,
    [](CGCamera* self, float offset, float delay, float scale, uint32_t time) -> int32_t {
        const CGCamera::Smooth& ease = self->smooth_target_offset_;
        const bool kept = camera_action_cam::keepsTargetOffsetEase(
            (self->state_ & CGCamera::eStateSmoothTargetOffset) != 0, ease.target, offset);
        if (kept) {
            delay = ease.delay;
            scale = ease.scale;
        }
        return CGCamera::setDesiredTargetOffset{}(self, offset, delay, scale, time);
    });
}  // namespace

void initializePitch(hookkit::HookTransaction& tx) {
    tx.attach(CGCamera::canSmoothTarget_hook{}, CGCamera::setDesiredTargetOffset{});
    tx.attach(dynamicPitch_site{}, targetFocus_site{}, overShoulderFade_site{}, CGCamera::canSmoothTargetFacing_hook{});
}
}  // namespace camera
