#pragma once

#include <cstdint>

class CGInputControl {
public:
    enum ControlFlag {
        // the bits follow the binding action, not the physical button
        eTurnOrAction = 0x1,
        eCameraOrSelect = 0x2,
        eMoveForward = 0x10,
        eMoveBackward = 0x20,
        eStrafeLeft = 0x40,
        eStrafeRight = 0x80,
        eTurnLeft = 0x100,
        eTurnRight = 0x200,
        eAutoRun = 0x1000,
        eIsMoving = 0x10000,
        eIsStrafing = 0x20000,
        eIsTurning = 0x40000,
        eIsPitching = 0x80000,
        eTrackingMove = 0x200000,
        eTrackingPitch = 0x400000,
        eTracking800000 = 0x800000,
        eTrackingTurn = 0x1000000,
        eMouseLook = 0x2000000,
        eMouseSteer = 0x4000000,
    };

    static constexpr uint32_t kTrackingFlags = eTrackingMove | eTrackingPitch | eTracking800000 | eTrackingTurn;
    static constexpr uint32_t kPlayerLookFlags = eTurnOrAction | eMouseLook;
    static constexpr uint32_t kCameraLookFlags = eCameraOrSelect | eMouseSteer;

    enum MouseMode {
        eMouseModeCursor = 0x1,
        eMouseMode2 = 0x2,
        eMouseMode4 = 0x4,
        eMouseMode6 = 0x6,
        eMouseMode10 = 0x10,
        eMouseMode20 = 0x20,
        eMouseMode40 = 0x40,
    };

    enum ClickType {
        eClickNone = 0x0,
        eClickLeft = 0x1,
        eClickRight = 0x2,
    };

    struct MOUSELOOKBINDING {
        TSHashObject<MOUSELOOKBINDING> hash_obj;
        char* action;
    };

    static constexpr uint32_t kMouseBusyFlags = CGInputControl::eTurnOrAction | CGInputControl::eCameraOrSelect |
        CGInputControl::eMouseLook | CGInputControl::eMouseSteer;

    inline static auto& input_event_time = *reinterpret_cast<uint32_t*>(0x00B499A4);

    uint32_t world_enter_time_;
    uint32_t control_flags_;
    float drag_dist_x_;
    float drag_dist_y_;
    uint32_t last_drag_move_frame_;
    uint32_t mouse_press_time_;
    uint32_t click_type_;
    TSHashTable<MOUSELOOKBINDING> bindings_table_;
    uint32_t has_override_yaw_;
    float override_yaw_;
    uint32_t has_override_pitch_;
    float override_pitch_;
    uint32_t both_mouse_buttons_pressed_;
    uint32_t mouse_mode_state_;
    uint32_t joystick_enabled_;
    uint32_t joystick_state_;
    float mouse_delta_x_;
    float mouse_delta_y_;
    void* wow_mouse_handle_;

    // mirrors IsMouseDrag (0x005F9600)
    [[nodiscard]]
    bool isMouseDrag(int32_t held_ms) const {
        if (held_ms >= 800) { return true; }
        return (drag_dist_x_ >= 8.0f || drag_dist_y_ >= 8.0f) && held_ms >= 200;
    }

    [[nodiscard]]
    bool isDragging(uint32_t now) const {
        if ((control_flags_ & kMouseBusyFlags) == 0) { return false; }
        return (control_flags_ & (eMouseLook | eMouseSteer)) != 0 ||
            isMouseDrag(static_cast<int32_t>(now - mouse_press_time_));
    }

    HOOKKIT_HOOK_HANDLE(get, 0x005F95D0, hookkit::Conv::eCdecl, CGInputControl*);
    // event
    HOOKKIT_HOOK(handleMouseMoveRelative, 0x005FBA60, hookkit::Conv::eThiscall, void, CGInputControl*, void*);
    // bits, time; nonzero when a bit was clear
    HOOKKIT_HOOK(setControlBit, 0x005FA170, hookkit::Conv::eThiscall, int32_t, CGInputControl*, uint32_t, uint32_t);
    // bits, time, keep smoothing
    HOOKKIT_HOOK(
        unsetControlBit, 0x005FA450, hookkit::Conv::eThiscall, int32_t, CGInputControl*, uint32_t, uint32_t, int32_t);
    // time, allowed (0 stops the mover)
    HOOKKIT_HOOK(updatePlayer, 0x005FBBC0, hookkit::Conv::eThiscall, void, CGInputControl*, uint32_t, int32_t);
    // clears eIsMoving | eAutoRun
    HOOKKIT_HOOK(updateMoveStopped, 0x005F95F0, hookkit::Conv::eThiscall, void, CGInputControl*);
};

static_assert(sizeof(CGInputControl) == 0x70);
