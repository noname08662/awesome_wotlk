#include "Camera.h"

#include <corecrt_math_defines.h>

#include <cstddef>
#include <cstdint>
#include <string>

#include "CameraActionCamCommand.h"
#include "CameraIndirect.h"
#include "CameraPort.h"
#include "CameraSettings.h"
#include "Extensions.h"

#include "include/Camera/CGCamera.h"
#include "include/Console/Console.h"
#include "include/Game/CGGameUI.h"
#include "include/Game/CGInputControl.h"
#include "include/Lib/Lua.h"
#include "include/ObjectManager/CGPlayer_C.h"
#include "include/ObjectManager/CGUnit_C.h"
#include "include/ObjectManager/ObjectManager.h"
#include "include/System/System.h"
#include "include/Widget/CSimpleCamera.h"

namespace camera {
namespace {
// cameraFov's default and range in its own units (fov = cvar * pi / 200 radians), not retail's
constexpr float kFovDefault = 100.0f;
constexpr float kFovMin = 90.0f;
constexpr float kFovMax = 150.0f;

float fovRadians(float fov) { return static_cast<float>(M_PI / 200.0 * fov); }

HOOKKIT_BIND(CSimpleCamera::ctor_hook, [](CSimpleCamera* self, float near_clip, float far_clip, float) {
    return self->ctor(near_clip, far_clip, fovRadians(extensions::console::kCvarRegistry->get<"cameraFov", float>()));
});

HOOKKIT_BIND(CGPlayer_C::shouldRender_hook, [](CGPlayer_C* self, uint32_t flags, int32_t* culled, int32_t* hidden) {
    self->shouldRender(flags, culled, hidden);
    if (self->getGuid() == object_mgr::getPlayerGuid()) { *hidden = 1; }
});

HOOKKIT_BIND(CGUnit_C::applyAlpha_hook, [](CGUnit_C* self, uint32_t time) {
    if (self->getGuid() != object_mgr::getPlayerGuid()) {
        self->applyAlpha(time);
        return;
    }
    const uint8_t alpha_scale = self->alpha_scale_;
    self->alpha_scale_ = 0;
    self->applyAlpha(time);
    self->alpha_scale_ = alpha_scale;
});

int32_t actionCamCommand(const char*, const char* arguments) {
    const camera_action_cam::ActionCamPreset* preset = camera_action_cam::findActionCamPreset(arguments);
    if (preset == nullptr) {
        camera_action_cam::actionCamHelp(
            [](const std::string& line) { game_console::write{}(line.c_str(), game_console::Color::eDefault); });
        return 1;
    }
    for (size_t i = 0; i < camera_action_cam::kActionCamCVars.size(); ++i) {
        if (const char* value = preset->values[i]) {
            extensions::console::kCvarRegistry->set(camera_action_cam::kActionCamCVars[i], value);
        }
    }
    game_console::write{}(camera_action_cam::actionCamSetMessage(*preset).c_str(), game_console::Color::eDefault);
    return 1;
}

// retail's Script_GetCameraZoom
int luaGetCameraZoom(LuaState* l) {
    const CGCamera* camera = CGCamera::get{}();
    if (camera == nullptr) { return 0; }
    lua::pushNumber(l, camera->smooth_distance_.target);
    return 1;
}

// retail's Script_GetCameraFOVDefaults
int luaGetCameraFOVDefaults(LuaState* l) {
    lua::pushNumber(l, kFovDefault);
    lua::pushNumber(l, kFovMin);
    lua::pushNumber(l, kFovMax);
    return 3;
}

// retail's Script_CenterCamera, on the clock 3.3.5a's camera eases run on
int luaCenterCamera(LuaState*) {
    constexpr float kPitch = 0.2617994f;
    constexpr float kScale = 0.25f;
    CGCamera* camera = CGCamera::get{}();
    if (camera == nullptr) { return 0; }
    const auto time = static_cast<uint32_t>(os::getAsyncTimeMs{}());
    CGCamera::setDesiredPitchAngle{}(camera, kPitch, 0.0f, kScale, time);
    float yaw = 0.0f;
    if (camera->ignore_facing_refs_ > 0) {
        CGUnit_C* unit = targetUnit(camera);
        if (unit == nullptr) { return 0; }
        yaw = camera->getChaseFacing(unit);
    }
    CGCamera::setDesiredYawAngle{}(camera, yaw, 0.0f, kScale, time);
    return 0;
}

int luaOpenCamera(LuaState* l) {
    lua::pushCFunction(l, luaGetCameraZoom);
    lua::setGlobal(l, "GetCameraZoom");
    lua::pushCFunction(l, luaGetCameraFOVDefaults);
    lua::setGlobal(l, "GetCameraFOVDefaults");
    lua::pushCFunction(l, luaCenterCamera);
    lua::setGlobal(l, "CenterCamera");
    return 0;
}

// retail's PLAYER_STARTED/STOPPED_MOVING, _LOOKING and _TURNING
class InputEvents {
public:
    static void registerEvents() {
        for (const Edge& edge : kEdges) {
            extensions::console::kEventRegistry->add(edge.started);
            extensions::console::kEventRegistry->add(edge.stopped);
        }
    }

    // a /reload finds keys still held: nothing was fired for them in this UI
    static void seed() {
        const CGInputControl* input = CGInputControl::get{}();
        last_ = input != nullptr ? read(input->control_flags_) : Reading{};
    }

    static void sync(const CGInputControl* input) {
        if (!game_ui::isInWorld()) { return; }
        for (const auto& [reading, started, stopped] : kEdges) {
            const bool now = read(input->control_flags_).*reading;
            bool& was = last_.*reading;
            if (now == was) { continue; }
            was = now;
            extensions::console::kEventRegistry->fire(now ? started : stopped, "");
        }
    }

private:
    struct Reading {
        bool moving;
        bool looking;
        bool turning;
    };

    struct Edge {
        bool Reading::* reading;
        const char* started;
        const char* stopped;
    };

    static constexpr std::array<Edge, 3> kEdges = {{
        {.reading = &Reading::moving, .started = "PLAYER_STARTED_MOVING", .stopped = "PLAYER_STOPPED_MOVING"},
        {.reading = &Reading::looking, .started = "PLAYER_STARTED_LOOKING", .stopped = "PLAYER_STOPPED_LOOKING"},
        {.reading = &Reading::turning, .started = "PLAYER_STARTED_TURNING", .stopped = "PLAYER_STOPPED_TURNING"},
    }};

    // moving is retail's CGInputControl::IsMoving on 3.3.5a's bits; looking and turning are 3.3.5a SetControlBit's
    // camera and player look groups
    static Reading read(uint32_t flags) {
        constexpr uint32_t kMoves = CGInputControl::eMoveForward | CGInputControl::eMoveBackward |
            CGInputControl::eStrafeLeft | CGInputControl::eStrafeRight | CGInputControl::eAutoRun |
            CGInputControl::kTrackingFlags;
        constexpr uint32_t kSteers =
            CGInputControl::eTurnLeft | CGInputControl::eTurnRight | CGInputControl::eCameraOrSelect;
        return {
            .moving = (flags & kMoves) != 0 || ((flags & kSteers) != 0 && (flags & CGInputControl::eTurnOrAction) != 0),
            .looking = (flags & CGInputControl::kCameraLookFlags) != 0,
            .turning = (flags & CGInputControl::kPlayerLookFlags) != 0
        };
    }

    static inline Reading last_;
};

HOOKKIT_BIND(CGInputControl::setControlBit_hook, [](CGInputControl* self, uint32_t bits, uint32_t time) -> int32_t {
    const int32_t result = self->setControlBit(bits, time);
    InputEvents::sync(self);
    return result;
});

HOOKKIT_BIND(CGInputControl::unsetControlBit_hook,
    [](CGInputControl* self, uint32_t bits, uint32_t time, int32_t keep_smoothing) -> int32_t {
        const int32_t result = self->unsetControlBit(bits, time, keep_smoothing);
        InputEvents::sync(self);
        return result;
    });

HOOKKIT_BIND(CGInputControl::updatePlayer_hook, [](CGInputControl* self, uint32_t time, int32_t allowed) {
    self->updatePlayer(time, allowed);
    InputEvents::sync(self);
});

HOOKKIT_BIND(CGInputControl::updateMoveStopped_hook, [](CGInputControl* self) {
    self->updateMoveStopped();
    InputEvents::sync(self);
});
}  // namespace

void initialize(hookkit::HookTransaction& tx) {
    auto& cvars = *extensions::console::kCvarRegistry;

    cvars.add<int>({
        .name = "showPlayer",
        .init = 1,
        .min{0},
        .max{1},
        .on_change = [](int show) {
            if ((show == 0) == CGPlayer_C::shouldRender_hook::attached.load()) { return; }
            static_cast<void>(show == 0 ? hookkit::HookTransaction::attachNow(
                                              CGPlayer_C::shouldRender_hook{}, CGUnit_C::applyAlpha_hook{})
                                        : hookkit::HookTransaction::detachNow(
                                              CGPlayer_C::shouldRender_hook{}, CGUnit_C::applyAlpha_hook{}));
        }
    });
    cvars.add<float>({
        .name = "cameraFov",
        .init = kFovDefault,
        .min{kFovMin},
        .max{kFovMax},
        .on_change = [](float fov) {
            if (CGCamera* camera = CGCamera::get{}()) { camera->fov_ = fovRadians(fov); }
        }
    });
    indirect::initialize(tx);

    Settings::registerCvars(cvars);
    // retail registers it from the first CGCamera ctor; the console's commands are up by the time the cvars are
    extensions::console::kOnCvarsLoaded->add([] {
        game_console::registerCommand{}("ActionCam", &actionCamCommand, game_console::Category::eGame, nullptr);
    });

    extensions::console::kLuaLibRegistry->add(luaOpenCamera);
    InputEvents::registerEvents();
    extensions::framescript::kOnEnter->add(&InputEvents::seed);
    extensions::framescript::kOnEnter->add([] { kStates->reset(); });
    extensions::framescript::kOnLeave->add([] { kStates->reset(); });

    // the ActionCam sites stay attached to prevent detach snapbacks
    initializeZoom(tx);
    initializeCollision(tx);
    initializePitch(tx);
    initializeSmoothing(tx);
    tx.attach(CSimpleCamera::ctor_hook{}, CGInputControl::setControlBit_hook{}, CGInputControl::unsetControlBit_hook{},
        CGInputControl::updatePlayer_hook{}, CGInputControl::updateMoveStopped_hook{});
}
}  // namespace camera
