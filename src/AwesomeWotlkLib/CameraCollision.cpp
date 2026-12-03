#include <array>
#include <cstdint>
#include <optional>
#include <span>

#include "CameraActionCamCollision.h"
#include "CameraIndirect.h"
#include "CameraPort.h"
#include "CameraSettings.h"

#include "include/Camera/CGCamera.h"
#include "include/Game/CGGameUI.h"
#include "include/Map/WorldScene.h"
#include "include/Math/Primitives.h"
#include "include/ObjectManager/CGUnit_C.h"
#include "include/ObjectManager/ObjectManager.h"
#include "include/World/CGWorldFrame.h"
#include "include/World/FrameTime.h"

namespace camera {
namespace {
using camera_action_cam::PositionOffset;

constexpr uint32_t kNoLiquids = ~(CGWorldFrame::eHitTestLiquid | CGWorldFrame::eHitTestAllLiquids);
static_assert(kNoLiquids == 0xFFFCFFFF);

struct HitFlags {
    uint32_t ray;
    uint32_t box;
};

HitFlags collisionFlags() {
    const uint32_t flags = CGCamera::getCollisionQueryFlags{}();
    if (indirect::enabled()) {
        constexpr uint32_t kNoBoundingModels = ~static_cast<uint32_t>(CGWorldFrame::eHitTestBoundingModels);
        return {
            .ray = (flags | indirect::kPassFadedRay) & kNoBoundingModels,
            .box = flags & kNoBoundingModels & kNoLiquids
        };
    }
    return {.ray = flags, .box = flags & kNoLiquids};
}

bool collideBox(uint32_t flags, const PositionOffset::Corners& corners, float& hit) {
    static_assert(sizeof(PositionOffset::Corners) == 8 * sizeof(Vec3f));
    CWFrustum frustum{};
    frustum.ctor();
    frustum.setCorners(reinterpret_cast<const Vec3f*>(&corners[0][0]));
    const bool collided = CGCamera::collideWithWorld{}(flags, &frustum, &hit) != 0;
    frustum.dtor();
    return collided;
}

// retail's position offset sweep on 3.3.5a's tests
void sweepPositionOffset(
    CGCamera* camera, CGUnit_C* unit, const Vec3f& look_at, float distance, const Vec3f* lead, Vec3f& offset) {
    constexpr Vec3f kZero{};
    Vec3f from;
    camera->getCameraPosition(&from, &look_at, distance, &kZero);
    if (lead != nullptr) { from = from + *lead; }
    const auto [ray_flags, box_flags] = collisionFlags();
    const float half = PositionOffset::boxHalf(unit != nullptr ? unit->movement_ptr_->bounding_radius_ : 0.0f);
    PositionOffset::sweep(
        from.data, offset.data, PositionOffset::kMargin, half,
        [&](std::span<const float, 3> a, std::span<const float, 3> b, float& t) {
            Vec3f p{a[0], a[1], a[2]};
            Vec3f q{b[0], b[1], b[2]};
            Vec3f hit_point{};
            const indirect::SweepRay sweep_ray;
            const bool hit = CGWorldFrame::intersect{}(&p, &q, &hit_point, &t, ray_flags, nullptr) != 0;
            return hit;
        },
        [&](const PositionOffset::Corners& corners, float& depth) {
            const bool collided = collideBox(box_flags, corners, depth);
            return collided;
        });
}

// cameraCollisionOffsetRecovery's hold on the sweep's share (not retail)
void holdSweepShare(
    CGCamera* camera, camera_action_cam::SweepShareHold& hold, float rate, const Vec3f& in, Vec3f& swept) {
    using camera_action_cam::SweepShareHold;
    const float dt = frame_time::tick_time_sec;
    hold.follow(camera->target_guid_);
    const float share = SweepShareHold::share(in.data, swept.data);
    const float held = hold.step(share, rate, dt);
    SweepShareHold::apply(swept.data, share, held);
}

// cameraCollisionOffsetRecovery's spring arm (not retail)
void springArm(CGCamera* camera, camera_action_cam::CameraState& state, float rate, const Vec3f& shoulder,
    const Vec3f& ray, float distance, Vec3f& cut, Vec3f& lead, Vec3f& shift) {
    const float dt = frame_time::tick_time_sec;
    camera_action_cam::SweepShareHold& hold = state.arm_hold;
    hold.follow(camera->target_guid_);
    const float share = PositionOffset::diagonalShare(state.collide_from, state.wall_distance);
    const float held = hold.step(share, rate, dt);
    PositionOffset::springArm(
        shoulder.data, ray.data, state.collide_from, distance, held, cut.data, lead.data, shift.data);
}

// CalcTargetCamera's CollideCameraWithWorld call, where retail runs the dynamic pitch state and adds the shoulder shift
// to the offset [ebp-0x40]. [ebp-8] holds the facing pitch + target_offset_ until the call overwrites it with the
// distance; the target is CalcTargetCamera's own [ebp+8], which the engine call never sees
HOOKKIT_NAMED_BIND_RAW(collideCameraWithWorld_call, 0x006074D5, 0x006074DA) {
    const uintptr_t applyActionCam =
        HOOKKIT_LAMBDA_ADDR([](CGCamera* camera, CGObject_C* target, float facing_pitch, Vec3f* offset) {
            using camera_action_cam::DynamicPitch;
            using camera_action_cam::OverShoulder;
            const Settings& s = *kSettings;
            camera_action_cam::CameraState& state = kStates->of(camera);
            CGUnit_C* unit = target->as<CGUnit_C, eTypemaskUnit>();
            const float dt = frame_time::tick_time_sec;
            state.pitch = facing_pitch - camera->target_offset_;
            state.shoulder_shift.reset();
            state.shoulder_ray.reset();
            // the offset holds RunShakes + RunBobs (0x0060725D-0x006072A0), which retail adds to the position offset;
            // moved there (getCameraPosition_call), the look target and the facet box see the shoulder shift alone
            state.motion_shift.reset();
            if (offset->x != 0.0f || offset->y != 0.0f || offset->z != 0.0f) {
                state.motion_shift = std::to_array(offset->data);
                offset->x = offset->y = offset->z = 0.0f;
            }

            const bool shoulder_enabled = s.isOverShoulderEnabled(camera);
            // not the mount display descriptor retail reads
            const bool mounted = unit != nullptr && unit->hasMountInStandBox();

            // the pull-in and the snap write the spring's distance, which CollideCameraWithWorld clamps its result to
            camera_action_cam::ZoomSpring& spring = state.zoom_spring;
            const DynamicPitch::StateInput pitch_in{
                .enabled = s.isDynamicPitchEnabled(camera),
                .over_shoulder = shoulder_enabled,
                .within_cutoff = s.isWithinSmartPivotCutoff(camera),
                .mounted = mounted,
                .pitch = state.pitch,
                .pitch_delta = camera->target_offset_,
                .desired_distance = camera->smooth_distance_.target,
            };
            if (state.dynamic_pitch.updateState(pitch_in, spring.distance, dt)) {
                camera->distance_ = spring.distance.value;
            }
            // CollideCameraWithWorld's first read
            const float desired_distance = camera->smooth_distance_.target;
            state.collide_from = camera->distance_ < desired_distance ? desired_distance : camera->distance_;
            state.wall_distance = state.collide_from;

            OverShoulder& over = state.over_shoulder;
            if (over.idle(shoulder_enabled)) { return; }
            const guid_t player = object_mgr::getPlayerGuid();
            const float shift = over.update(
                {
                    .enabled = shoulder_enabled,
                    .shoulder = s.over_shoulder,
                    .radius = targetSelectionRadius(target),
                    .self_targeted = target->getGuid() == player && player == object_mgr::getTargetGuid(),
                    .mounted = mounted,
                },
                dt);

            Vec3f left;
            camera->getLeftVector(&left);
            const Vec3f share = left * shift;
            *offset += share;
            state.shoulder_shift = std::to_array(share.data);
        });
    constexpr uintptr_t kJmp = collideCameraWithWorld_call::target();
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .scratchReg(Reg::eDx)  // eax carries the collision bits back
        .step(pushLea(Reg::eBp, -0x40))
        .step(pushMem(Reg::eBp, -0x08))
        .step(pushMem(Reg::eBp, 0x08))
        .step(pushReg(Reg::eSi))  // this
        .step(callTo(applyActionCam, 16))
        .step(movRegReg(Reg::eCx, Reg::eSi))
        .build(CGCamera::collideCameraWithWorld_hook::kAddress, jmpTo(kJmp), 0);
};

// the distance ray's end [ebp-0x18] becomes retail's diagonal to the camera position with the look offset [ebp+0x14]
// (the shoulder shift alone), before 3.3.5a's flying mount raise. Replays fld [esi+0x13C]
HOOKKIT_NAMED_BIND_RAW(diagonalRayEnd_site, 0x00606089, 0x0060608F) {
    const uintptr_t diagonalRayEnd = HOOKKIT_LAMBDA_ADDR([](CGCamera* camera, Vec3f* end, const Vec3f* look_offset) {
        const camera_action_cam::CameraState* state = kStates->find(camera);
        if (state == nullptr) { return; }
        if (!state->shoulder_shift) { return; }
        PositionOffset::diagonal(end->data, look_offset->data);
    });
    constexpr uintptr_t kJmp = diagonalRayEnd_site::target();
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .step(pushMem(Reg::eBp, 0x14))   // the look offset
        .step(pushLea(Reg::eBp, -0x18))  // the ray end
        .step(pushReg(Reg::eSi))         // this
        .build(diagonalRayEnd, jmpTo(kJmp, fldMem(Reg::eSi, 0x13C)));
};

// the distance ray's hit (the fraction at [ebp+0x18]) scales the look offset as the fmul at 0x00606113 right after
// scales the distance, and puts the wall's distance at that fraction. Replays fld [edi] / or [ebp-4], 0x10000
HOOKKIT_NAMED_BIND_RAW(diagonalRayHit_site, 0x0060610A, 0x00606113) {
    const uintptr_t diagonalRayHit = HOOKKIT_LAMBDA_ADDR([](CGCamera* camera, Vec3f* look_offset, const float* t) {
        camera_action_cam::CameraState* state = kStates->find(camera);
        if (state == nullptr || !state->shoulder_shift) { return; }
        PositionOffset::rayHit(*t, look_offset->data);
        state->shoulder_ray = std::to_array(look_offset->data);
        state->wall_distance = state->collide_from * *t;
    });
    constexpr uintptr_t kJmp = diagonalRayHit_site::target();
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .step(pushLea(Reg::eBp, 0x18))  // the hit fraction
        .step(pushMem(Reg::eBp, 0x14))  // the look offset
        .step(pushReg(Reg::eSi))        // this
        .build(
            diagonalRayHit, jmpTo(kJmp, fldMem(Reg::eDi), orMemImm(Reg::eBp, -0x04, CGCamera::eStateDistanceCollided)));
};

struct BoxGate {
    CGUnit_C* unit = nullptr;
    bool head_on = false;
    bool head_easing = false;
    bool open = false;
};

BoxGate boxGateAt(const CGCamera* camera, const camera_action_cam::CameraState& state) {
    const Settings& s = *kSettings;
    BoxGate gate{.unit = targetUnit(camera)};
    gate.head_on = gate.unit != nullptr && s.head_strength > 0.0f && !s.keepCentered();
    gate.head_easing = gate.unit != nullptr && state.head_movement.sweepable();
    gate.open = PositionOffset::boxGate(
        state.shoulder_shift.has_value(), state.motion_shift.has_value(), gate.head_on, gate.head_easing);
    return gate;
}

// CollideCameraWithWorld's GetCameraDistance call (3.3.5a's near plane facet test), or retail's distance box on the box
// gate's frames; eax carries the result to the test at 0x00606151
HOOKKIT_NAMED_BIND_RAW(distanceCollision_call, 0x0060614C, 0x00606151) {
    const uintptr_t distanceCollision = HOOKKIT_LAMBDA_ADDR(
        [](CGCamera* camera, float* distance, const Vec3f* position, const Vec3f* target, uint32_t flags) -> int32_t {
            camera_action_cam::CameraState* state = kStates->find(camera);
            const BoxGate gate = state != nullptr ? boxGateAt(camera, *state) : BoxGate{};
            int32_t collided;
            if (!gate.open) {
                collided = camera->getCameraDistance(distance, position, target, flags);
            } else {
                const float half = PositionOffset::distanceBoxHalf(
                    gate.unit != nullptr ? gate.unit->movement_ptr_->bounding_radius_ : 0.0f);
                float hit = 0.0f;
                float range = 0.0f;
                const bool box_collided = PositionOffset::distanceBox(
                    target->data, position->data, half,
                    [&](const PositionOffset::Corners& corners, float& h) {
                        const bool box_hit = collideBox(flags & kNoLiquids, corners, h);
                        return box_hit;
                    },
                    *distance, hit, range);
                collided = box_collided ? 1 : 0;
            }
            if (state != nullptr) { state->wall_distance = PositionOffset::marginStep(state->collide_from, *distance); }
            return collided;
        });
    constexpr uintptr_t kJmp = distanceCollision_call::target();
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .scratchReg(Reg::eDx)     // eax carries the result back
        .step(pushReg(Reg::eSi))  // this, ahead of the call's own four
        .build(distanceCollision, jmpTo(kJmp), 20);
};

// CalcTargetCamera's GetCameraPosition call: its offset [ebp-0x4C] (zero) becomes retail's position offset (shakes,
// bobs, head movement and the shoulder share the collision took off the look target), swept unless telescoping
HOOKKIT_NAMED_BIND_RAW(getCameraPosition_call, 0x0060759E, 0x006075A3) {
    const uintptr_t applyPositionOffset =
        HOOKKIT_LAMBDA_ADDR([](CGCamera* camera, Vec3f* offset, Vec3f* look_at, float distance) {
            camera_action_cam::CameraState& state = kStates->of(camera);
            state.position_shift.reset();
            // retail's order: the shakes, the bobs, then the head movement
            Vec3f shift = state.motion_shift ? toVec(*state.motion_shift) : Vec3f{};
            state.motion_shift.reset();
            CGUnit_C* unit = targetUnit(camera);
            if (unit != nullptr) {
                camera_action_cam::HeadMovement& head = state.head_movement;
                updateHeadMovement(camera, unit, head);
                if (!head.zero()) {
                    for (int i = 0; i < 3; ++i) {
                        shift[i] += head.offset[i];
                    }
                }
            }

            const bool collided = !camera->isTelescope();
            const float recovery = kSettings->collision_recovery;
            const bool recovering = recovery > 0.0f;
            const bool arm = collided && state.shoulder_shift && recovering;
            Vec3f lead{};
            if (collided && state.shoulder_shift) {
                const Vec3f shoulder = toVec(*state.shoulder_shift);
                const Vec3f ray = toVec(state.shoulder_ray ? *state.shoulder_ray : *state.shoulder_shift);
                Vec3f cut;
                if (arm) {
                    springArm(camera, state, recovery, shoulder, ray, distance, cut, lead, shift);
                } else {
                    PositionOffset::carry(shoulder.data, ray.data, state.collide_from, distance, cut.data, shift.data);
                }
                *look_at -= cut;
            }
            if (!arm) { state.arm_hold.release(); }
            const bool any = shift.x != 0.0f || shift.y != 0.0f || shift.z != 0.0f;
            const bool led = lead.x != 0.0f || lead.y != 0.0f || lead.z != 0.0f;
            if (!any || !collided || !recovering) { state.sweep_hold.release(); }
            if (!any && !led) { return; }
            if (collided && any) {
                const Vec3f unswept = shift;
                sweepPositionOffset(camera, unit, *look_at, distance, arm ? &lead : nullptr, shift);
                if (recovering) { holdSweepShare(camera, state.sweep_hold, recovery, unswept, shift); }
            }
            if (arm) { shift = lead + shift; }

            *offset += shift;
            state.position_shift = std::to_array(shift.data);
        });
    constexpr uintptr_t kJmp = getCameraPosition_call::target();
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .scratchReg(Reg::eDx)  // eax carries the position back
        .step(pushMem(Reg::eBp, -0x08))
        .step(pushLea(Reg::eBp, -0x24))
        .step(pushLea(Reg::eBp, -0x4C))
        .step(pushReg(Reg::eSi))  // this
        .step(callTo(applyPositionOffset, 16))
        .step(movRegReg(Reg::eCx, Reg::eSi))
        .build(CGCamera::getCameraPosition_hook::kAddress, jmpTo(kJmp), 0);
};

// CalcTargetCamera's BumpCameraPositionFromLiquid call, then shiftLookAt: retail faces the look target + position
// offset, so the offset moves the camera without turning it. eax carries the position back; ecx and edx are dead after
// the call
HOOKKIT_NAMED_BIND_RAW(bumpCameraPosition_call, 0x006075C8, 0x006075CD) {
    const uintptr_t shiftLookAt = HOOKKIT_LAMBDA_ADDR([](CGCamera* camera, Vec3f* look_at) {
        camera_action_cam::CameraState& state = kStates->of(camera);
        if (!state.position_shift) { return; }
        state.look_at = std::to_array(look_at->data);
        *look_at += toVec(*state.position_shift);
    });
    constexpr uintptr_t kJmp = bumpCameraPosition_call::target();
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .scratchReg(Reg::eDx)
        .step(callTo(CGCamera::bumpCameraPositionFromLiquid_hook::kAddress))
        .step(pushReg(Reg::eAx))
        .step(pushLea(Reg::eBp, -0x24))  // look_at
        .step(pushReg(Reg::eSi))         // this
        .build(shiftLookAt, jmpTo(kJmp, popReg(Reg::eAx)), 8);
};

// the height ray reaches the margin past the height, as retail's (a ceiling within it still pulls the camera down)
HOOKKIT_NAMED_BIND_RAW(heightRayReach_site, 0x00605EE1, 0x00605EE6) {
    constexpr uintptr_t kJmp = heightRayReach_site::target();
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .step(fldSt(0))
        .step(faddAbs(&camera_action_cam::kCollisionMargin))
        .step(faddpSt(2))
        .step(pushReg(Reg::eDx))  // &hit fraction, World::Intersect's 4th argument (a call-free build pops nothing)
        .build(jmpTo(kJmp));
};

// the height ray's hit collides at the fraction of h + margin, and always pulls back, as retail's
HOOKKIT_NAMED_BIND_RAW(heightRayHit_site, 0x00605F14, {"jmpback", 0x00605F1F}, {"pullBack", 0x00605F33}) {
    constexpr uintptr_t kPullBack = heightRayHit_site::target("pullBack");
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .step(movMemImm(Reg::eBp, -0x04, CGCamera::eStateHeightCollided))
        .step(fldMem(Reg::eDi))
        .step(faddAbs(&camera_action_cam::kCollisionMargin))
        .step(fmulpSt(1))
        .step(fstpMem(Reg::eDi))
        .build(jmpTo(kPullBack));
};

// the height pull-back by retail's margin, floored at 0 (NaN too), where 3.3.5a's floor sat 0.111 above the
// minimum height
HOOKKIT_NAMED_BIND_RAW(collisionHeightMargin_site, 0x00605F33, 0x00605F52) {
    constexpr uintptr_t kJmp = collisionHeightMargin_site::target();
    return CallsiteTrampolineBuilder{}
        .assertOnBuildFailure()
        .step(fldMem(Reg::eDi))
        .step(fsubAbs(&camera_action_cam::kCollisionMargin))
        .step(rawA([](asmjit::x86::Assembler& a) {  // st0 floored at 0, NaN included (clobbers ax)
            namespace x86 = asmjit::x86;
            const asmjit::Label floor = a.new_label();
            const asmjit::Label kept = a.new_label();
            a.fldz();
            a.fxch(x86::st1);
            a.fcom(x86::st1);
            a.fnstsw(x86::ax);
            a.test(x86::ah, 0x41);
            a.jnz(floor);  // h - margin <= 0, or NaN
            a.fstp(x86::st1);
            a.jmp(kept);
            a.bind(floor);
            a.fstp(x86::st0);
            a.bind(kept);
        }))
        .step(fstpMem(Reg::eDi))
        .build(jmpTo(kJmp));
};

class TargetHeightFloor {
public:
    struct Lowered {
        Lowered() { value_ = camera_action_cam::kOverrideMinHeight; }

        ~Lowered() { value_ = camera_action_cam::kMinHeight; }

        Lowered(const Lowered&) = delete;
        Lowered& operator=(const Lowered&) = delete;
        Lowered(Lowered&&) = delete;
        Lowered& operator=(Lowered&&) = delete;
    };

    static const float* address() { return &value_; }

private:
    static inline float value_ = camera_action_cam::kMinHeight;
};

HOOKKIT_NAMED_BIND_RAW(dismountResetCamera_call, 0x0073DA41, 0x0073DA46) {
    const uintptr_t dismountResetCamera = HOOKKIT_LAMBDA_ADDR([](guid_t guid) {
        const TargetHeightFloor::Lowered floor;
        game_ui::resetCamera{}(guid);
    });
    constexpr uintptr_t kJmp = dismountResetCamera_call::target();
    return CallsiteTrampolineBuilder{}.assertOnBuildFailure().build(dismountResetCamera, jmpTo(kJmp), 0);
};

HOOKKIT_BIND(CGCamera::addShakeOffset_hook,
    [](Vec3f* offset, float facing, float amplitude, float time, float frequency, int32_t type, float damping,
        int32_t dir) {
        const float strength = camera_action_cam::shakeStrength(kSettings->shake_strength);
        if (strength == 0.0f) { return; }
        CGCamera::addShakeOffset{}(offset, facing, amplitude * strength, time, frequency, type, damping, dir);
    });
}  // namespace

void initializeCollision(hookkit::HookTransaction& tx) {
    tx.forceWrite<const float*>(CGCamera::kCollisionMarginDistanceArg, &camera_action_cam::kCollisionMargin);
    tx.forceWrite<const float*>(CGCamera::kCollisionMarginSnapArg, &camera_action_cam::kCollisionMargin);
    tx.forceWrite<const float*>(CGCamera::kCollisionSnapStepArg, &camera_action_cam::kCollisionSnapStep);
    tx.forceWrite<const float*>(CGCamera::kTargetHeightFloorArg, TargetHeightFloor::address());
    tx.attach(collideCameraWithWorld_call{}, diagonalRayEnd_site{}, diagonalRayHit_site{}, distanceCollision_call{},
        getCameraPosition_call{}, bumpCameraPosition_call{}, heightRayReach_site{}, heightRayHit_site{},
        collisionHeightMargin_site{}, dismountResetCamera_call{}, CGCamera::addShakeOffset{});
}
}  // namespace camera
