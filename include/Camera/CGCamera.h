#pragma once

#include <cstddef>
#include <cstdint>

#include "BaseTypes.h"

#include "CVar/CVar.h"
#include "Lib/Storm.h"
#include "Math/Primitives.h"
#include "UI/CGBarberShop.h"
#include "Widget/CSimpleCamera.h"

class CGObject_C;
class CGUnit_C;
class CM2Model;
class CWFrustum;
struct LuaState;

class CVehicleCamera_C {
public:
    unk_t _unk_00[33];
    float facing_;
};

class CGCamera : public CSimpleCamera {
public:
    enum State : uint32_t {
        eStateFreeLook = 0x00000001,
        eStateUnderwaterChecked = 0x00000002,
        eStateTargetLoaded = 0x00000004,
        eStateTelescope = 0x00000008,
        eStateTargetSet = 0x00000010,
        eStateKeepSmoothing = 0x00000020,
        eStateViewModified = 0x00000040,
        eStateHeightInitialized = 0x00000080,
        eStateTracking = 0x00000100,
        eStateMoving = 0x00000200,
        eStateUncontrolled = 0x00001000,
        eStateIgnoringFacing = 0x00002000,
        eStateFreeLookSynced = 0x00004000,
        eStateTelescopeIn = 0x00008000,
        eStateDistanceCollided = 0x00010000,
        eStateHeightCollided = 0x00020000,
        eStateAboveLiquid = 0x00100000,
        eStateSubmerged = 0x00200000,
        eStateSmoothFlyingHeight = 0x00400000,
        eStateMountHeightSet = 0x00800000,
        eStateSmoothYaw = 0x01000000,
        eStateSmoothPitch = 0x02000000,
        eStateSmoothDistance = 0x04000000,
        eStateSmoothTargetOffset = 0x08000000,
        eStateSmoothGroundTilt = 0x10000000,
        eStateSmoothHeight = 0x20000000,
        eStateSmoothFov = 0x40000000,
        eStateTelescopeOut = 0x80000000,
    };

    enum Flags : uint32_t {
        eFlagAutoInteract = 0x00000001,
        eFlagTargetFreeLook = 0x00000002,
        eFlagFreeLookSynced = 0x00000004,
        eFlagSeatZoomMinOverride = 0x00000008,
        eFlagSeatZoomMaxOverride = 0x00000010,
        eFlagVehicleExitZoom = 0x00000020,
        eFlagZoomLocked = 0x00000040,
    };

    enum Motion : uint32_t {
        eMotionIn,
        eMotionOut,
        eMotionRight,
        eMotionLeft,
        eMotionUp,
        eMotionDown,
        eMotionCount,
    };

    enum MotionFlags : uint32_t {
        eMotionInActive = 0x00000001,
        eMotionInInterrupted = 0x00000002,
        eMotionOutActive = 0x00000004,
        eMotionOutInterrupted = 0x00000008,
    };

    // one cameraView slot: cvar columns distance, pitch, yaw
    struct View {
        float distance;
        float pitch;
        float yaw;
    };

    static_assert(sizeof(View) == 0xC);

    struct Smooth {
        uint32_t start_time_ms;
        float rate;
        float target;
        float start_value;
        float scale;
        float delay;
    };

    static_assert(sizeof(Smooth) == 0x18);

    struct CameraShake {
        enum Type : int32_t {
            eSine = 0,
            eDecayedSine = 1,
        };

        enum Dir : int32_t {
            eFwd = 0,
            eRight = 1,
            eUp = 2,
        };

        TSLink<CameraShake> link;
        Type type;
        Dir dir;
        float amplitude;
        float frequency;
        float duration;
        float time_offset;
        float damping;
        Vec3f position;
        uint32_t start_time;
    };

    static_assert(sizeof(CameraShake) == 0x34);

    CM2Model* model_;
    uint32_t some_time_;
    uint32_t model_camera_handle_;
    Mat4x3<float> model_matrix_;
    uint32_t _unused_84;
    guid_t target_guid_;
    guid_t face_target_guid_;
    State state_;
    Flags flags_;
    guid_t relative_to_;
    float terrain_tilt_;
    int32_t ignore_facing_refs_;
    int32_t ground_tilt_refs_;
    uint32_t view_index_;
    View views_[8];
    float distance_;
    float yaw_;
    float pitch_;
    float roll_;
    float height_;
    float yaw_offset_;
    float target_offset_;
    float ground_tilt_;
    float target_fov_;
    float flying_mount_height_;
    Vec3f bob_offset_;
    float target_height_near_;
    float target_height_far_;
    float target_height_swim_;
    float mount_height_;
    uint32_t height_changed_time_ms_;
    MotionFlags motion_flags_;
    uint32_t motion_start_time_[6];
    uint32_t motion_stop_time_[6];
    uint32_t motion_end_time_[6];
    float motion_speed_[6];
    Vec3f target_position_;
    float _unused_1D0;
    float target_facing_;
    uint32_t terrain_tilt_time_;
    float free_look_yaw_;
    Smooth smooth_distance_;
    Smooth smooth_ground_tilt_;
    Smooth smooth_height_;
    Smooth smooth_pitch_;
    Smooth smooth_target_offset_;
    Smooth smooth_yaw_;
    Smooth smooth_fov_;
    uint32_t bob_time_;
    float bob_duration_;
    Vec3f bob_start_;
    uint32_t _unused_29C;
    int32_t underwater_;
    uint32_t was_flying_;
    Smooth smooth_flying_height_;
    float collide_extent_;
    uint32_t vehicle_zoom_enabled_;
    float override_distance_min_;
    float override_distance_max_;
    float vehicle_exit_zoom_distance_;
    uint32_t vehicle_yaw_start_time_;
    uint32_t vehicle_yaw_end_time_;
    float vehicle_yaw_from_;
    float vehicle_yaw_to_;
    float vehicle_yaw_offset_;
    uint32_t vehicle_pitch_start_time_;
    uint32_t vehicle_pitch_end_time_;
    float vehicle_pitch_from_;
    float vehicle_pitch_to_;
    float vehicle_pitch_offset_;
    uint32_t vehicle_tracking_style_;
    TSList<CameraShake> shakes_;
    uint32_t prev_view_index_;
    float prev_distance_;
    float pre_telescope_distance_;
    float telescope_pitch_offset_;
    CVehicleCamera_C* vehicle_camera_;

    HOOKKIT_HOOK_HANDLE(get, 0x004F5960, hookkit::Conv::eCdecl, CGCamera*);
    // target, distance, height, offset, liquid, extent
    HOOKKIT_HOOK(collideCameraWithWorld, 0x00605D60, hookkit::Conv::eThiscall, State, CGCamera*, const Vec3f*, float*,
        float*, const Vec3f*, float, float*);

    static constexpr uintptr_t kCollisionMargin = 0x00A1E354;
    static constexpr uintptr_t kCollisionMarginDistanceArg = 0x0060617D;
    static constexpr uintptr_t kCollisionMarginSnapArg = 0x006076CF;
    static constexpr uintptr_t kCollisionSnapStepArg = 0x006076DE;
    static constexpr uintptr_t kTargetHeightFloorArg = 0x0060530B;

    HOOKKIT_HOOK(canSmoothTargetFacing, 0x005FFDE0, hookkit::Conv::eThiscall, uint32_t, CGCamera*, CGObject_C*);
    HOOKKIT_HOOK(canSmoothTarget, 0x00602600, hookkit::Conv::eThiscall, int32_t, CGCamera*);
    // out, target, distance, offset
    HOOKKIT_HOOK(getCameraPosition, 0x00601D60, hookkit::Conv::eThiscall, Vec3f*, CGCamera*, Vec3f*, const Vec3f*,
        float, const Vec3f*);
    // distance, position, target, flags
    HOOKKIT_HOOK(getCameraDistance, 0x006059E0, hookkit::Conv::eThiscall, int32_t, CGCamera*, float*, const Vec3f*,
        const Vec3f*, uint32_t);
    // out, target, distance, position
    HOOKKIT_HOOK(bumpCameraPositionFromLiquid, 0x006061D0, hookkit::Conv::eThiscall, Vec3f*, CGCamera*, Vec3f*,
        const Vec3f*, float, const Vec3f*);
    // time
    HOOKKIT_HOOK(updateVehiclePitchOffset, 0x006007B0, hookkit::Conv::eThiscall, void, CGCamera*, uint32_t);
    // time
    HOOKKIT_HOOK(updateMotion, 0x006000E0, hookkit::Conv::eThiscall, void, CGCamera*, uint32_t);
    // target, time
    HOOKKIT_HOOK(updateTargetSmoothing, 0x00603D30, hookkit::Conv::eThiscall, void, CGCamera*, CGObject_C*, uint32_t);
    // target, time
    HOOKKIT_HOOK(updateTargetHeight, 0x00604640, hookkit::Conv::eThiscall, void, CGCamera*, CGObject_C*, uint32_t);
    // target, time
    HOOKKIT_HOOK(calcTargetCamera, 0x00606F90, hookkit::Conv::eThiscall, void, CGCamera*, CGObject_C*, uint32_t);
    // target (null clears it), free look
    HOOKKIT_HOOK(setTarget, 0x006066E0, hookkit::Conv::eThiscall, void, CGCamera*, CGObject_C*, int32_t);
    // offset, facing, amplitude, time, frequency, type (1: decayed sine), damping, dir (0 forward, 1 right, 2 up)
    HOOKKIT_HOOK_HANDLE(addShakeOffset, 0x005FE6C0, hookkit::Conv::eStdcall, void, Vec3f*, float, float, float, float,
        int32_t, float, int32_t);
    // view, blend style, transition
    HOOKKIT_HOOK(setView, 0x00603330, hookkit::Conv::eThiscall, void, CGCamera*, int32_t, int32_t, int32_t);
    // target; nonzero once its model is loaded
    HOOKKIT_HOOK(finishLoadingTarget, 0x00604E00, hookkit::Conv::eThiscall, int32_t, CGCamera*, CGObject_C*);
    // distance, time, duration (0: at cameraDistanceMoveSpeed)
    HOOKKIT_HOOK(zoomIn, 0x005FF950, hookkit::Conv::eThiscall, void, CGCamera*, float, uint32_t, float);
    // the same for the zoom out
    HOOKKIT_HOOK(zoomOut, 0x005FFA60, hookkit::Conv::eThiscall, void, CGCamera*, float, uint32_t, float);
    // Script_MoveView*Start (Lua MoveViewInStart(speed) etc.)
    HOOKKIT_HOOK_HANDLE(moveViewInStart, 0x005FF080, hookkit::Conv::eCdecl, int, LuaState*);
    HOOKKIT_HOOK_HANDLE(moveViewOutStart, 0x005FF0D0, hookkit::Conv::eCdecl, int, LuaState*);
    HOOKKIT_HOOK_HANDLE(moveViewRightStart, 0x005FF120, hookkit::Conv::eCdecl, int, LuaState*);
    HOOKKIT_HOOK_HANDLE(moveViewLeftStart, 0x005FF170, hookkit::Conv::eCdecl, int, LuaState*);
    HOOKKIT_HOOK_HANDLE(moveViewUpStart, 0x005FF1C0, hookkit::Conv::eCdecl, int, LuaState*);
    HOOKKIT_HOOK_HANDLE(moveViewDownStart, 0x005FF210, hookkit::Conv::eCdecl, int, LuaState*);
    // distance, time, duration, lock
    HOOKKIT_HOOK(
        zoomToDistance, 0x005FFB70, hookkit::Conv::eThiscall, void, CGCamera*, float, uint32_t, float, int32_t);
    // enabled, duration, animate
    HOOKKIT_HOOK(setVehicleZoomEnabled, 0x00600590, hookkit::Conv::eThiscall, void, CGCamera*, int32_t, float, int32_t);
    HOOKKIT_HOOK(setVehicleSeatZoomMinDistance, 0x00600840, hookkit::Conv::eThiscall, void, CGCamera*, float);
    HOOKKIT_HOOK(setVehicleSeatZoomMaxDistance, 0x00600890, hookkit::Conv::eThiscall, void, CGCamera*, float);
    // default 0
    HOOKKIT_HOOK(setVehicleSeatZoomMinDistanceToDefault, 0x006008E0, hookkit::Conv::eThiscall, void, CGCamera*);
    // default 50
    HOOKKIT_HOOK(setVehicleSeatZoomMaxDistanceToDefault, 0x00600920, hookkit::Conv::eThiscall, void, CGCamera*);

    static constexpr uintptr_t kDistanceMoveSpeedDefaultArg = 0x005FDA37;
    inline static auto& distance_move_speed_cvar = *reinterpret_cast<CVar**>(0x00C24E58);  // cameraDistanceMoveSpeed
    inline static auto& distance_max_factor_cvar = *reinterpret_cast<CVar**>(0x00C24988);  // cameraDistanceMaxFactor
    inline static auto& distance_max_cvar = *reinterpret_cast<CVar**>(0x00C2498C);         // cameraDistanceMax
    inline static auto& water_collision_cvar = *reinterpret_cast<CVar**>(0x00C249B4);
    inline static auto& smooth_style_cvar = *reinterpret_cast<CVar**>(0x00C24C1C);  // cameraSmoothStyle

    // CGWorldFrame::kCursorCollisionFlags | eHitTestWmoPolys20, plus eHitTestAllLiquids with water_collision_cvar
    HOOKKIT_HOOK_HANDLE(getCollisionQueryFlags, 0x005FEC50, hookkit::Conv::eCdecl, uint32_t);
    // unit
    HOOKKIT_HOOK(getChaseFacing, 0x006009E0, hookkit::Conv::eThiscall, float, CGCamera*, CGUnit_C*);

    static constexpr hookkit::WildAbi<3> kCollideWithWorldAbi = {{{hookkit::ArgLoc::inReg(hookkit::Reg::eAx),
        hookkit::ArgLoc::inReg(hookkit::Reg::eBx), hookkit::ArgLoc::onStack(0)}}};
    // flags, frustum, hit
    HOOKKIT_HOOK_WILD_HANDLE(collideWithWorld, 0x006057B0, hookkit::Conv::eUsercall, int32_t, kCollideWithWorldAbi,
        uint32_t, CWFrustum*, float*);

    static constexpr hookkit::WildAbi<5> kSmoothSetDistanceAbi = {
        {{hookkit::ArgLoc::inReg(hookkit::Reg::eCx), hookkit::ArgLoc::onStack(0), hookkit::ArgLoc::onStack(4),
            hookkit::ArgLoc::onStack(8), hookkit::ArgLoc::onStack(12)}}};
    // distance, delay, scale, time
    HOOKKIT_HOOK_WILD_HANDLE(smoothSetDistance, 0x00600E00, hookkit::Conv::eUserpurge, int32_t, kSmoothSetDistanceAbi,
        CGCamera*, float, float, float, uint32_t);

    static constexpr hookkit::WildAbi<4> kStartSmoothDistanceAbi = {{{hookkit::ArgLoc::inReg(hookkit::Reg::eCx),
        hookkit::ArgLoc::onStack(0), hookkit::ArgLoc::onStack(4), hookkit::ArgLoc::onStack(8)}}};
    // distance, duration, start time
    HOOKKIT_HOOK_WILD_HANDLE(startSmoothDistance, 0x005FE950, hookkit::Conv::eUserpurge, int32_t,
        kStartSmoothDistanceAbi, CGCamera*, float, float, uint32_t);

    static constexpr hookkit::WildAbi<5> kSetDesiredTargetOffsetAbi = {
        {{hookkit::ArgLoc::inReg(hookkit::Reg::eCx), hookkit::ArgLoc::onStack(0), hookkit::ArgLoc::onStack(4),
            hookkit::ArgLoc::onStack(8), hookkit::ArgLoc::onStack(12)}}};
    // offset, delay, scale, time
    HOOKKIT_HOOK_WILD_HANDLE(setDesiredTargetOffset, 0x006012D0, hookkit::Conv::eUserpurge, int32_t,
        kSetDesiredTargetOffsetAbi, CGCamera*, float, float, float, uint32_t);
    HOOKKIT_HOOK_WILD_HANDLE(setDesiredPitchAngle, 0x00601190, hookkit::Conv::eUserpurge, int32_t,
        kSetDesiredTargetOffsetAbi, CGCamera*, float, float, float, uint32_t);
    HOOKKIT_HOOK_WILD_HANDLE(setDesiredYawAngle, 0x00601410, hookkit::Conv::eUserpurge, int32_t,
        kSetDesiredTargetOffsetAbi, CGCamera*, float, float, float, uint32_t);

    [[nodiscard]]
    bool isTelescope() const {
        return (state_ & eStateTelescope) != 0;
    }

    [[nodiscard]]
    float zoomMinDistance() const {
        if ((flags_ & eFlagSeatZoomMinOverride) != 0) { return override_distance_min_; }
        return barber_shop::enabled != 0 ? barber_shop::min_camera_distance : 0.0f;
    }

    static double clampZoomMax(double distance) {
        if (distance < 0.0) { return 0.0; }
        return distance < 50.0 ? distance : 50.0;
    }

    [[nodiscard]]
    double zoomMaxDistance() const {
        if ((flags_ & eFlagSeatZoomMaxOverride) != 0) { return override_distance_max_; }
        if (vehicle_zoom_enabled_ != 0) { return 50.0; }
        return clampZoomMax(static_cast<double>(distance_max_factor_cvar->float_value_) *
            static_cast<double>(distance_max_cvar->float_value_));
    }
};

static_assert(sizeof(CGCamera) == 0x320);
