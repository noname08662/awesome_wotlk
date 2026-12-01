#include <cmath>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <utility>

#include "CameraActionCamZoom.h"
#include "CameraPort.h"
#include "CameraSettings.h"
#include "Extensions.h"

#include "include/CVar/CVar.h"
#include "include/Camera/CGCamera.h"
#include "include/Game/CGInputControl.h"
#include "include/Lib/Lua.h"
#include "include/ObjectManager/CGUnit_C.h"
#include "include/World/FrameTime.h"

namespace camera {
namespace {
bool zoomSpringRequested(const CGCamera* camera, const camera_action_cam::CameraState& state) {
    const Settings& s = *kSettings;
    return s.zoom_spring != 0 || !state.dynamic_pitch.idle(s.isDynamicPitchEnabled(camera)) ||
        s.isOverShoulderRequested();
}

camera_action_cam::CameraState* springOwner(const CGCamera* camera) {
    camera_action_cam::CameraState* state = kStates->find(camera);
    return state != nullptr && state->zoom_spring.owns ? state : nullptr;
}

bool retailMotions(CGCamera* camera) {
    const camera_action_cam::CameraState& state = kStates->of(camera);
    return state.zoom_spring.owns || zoomSpringRequested(camera, state);
}

template <typename F>
void withDistance(CGCamera* camera, float distance, F&& f) {
    const float kept = camera->distance_;
    camera->distance_ = distance;
    std::forward<F>(f)();
    camera->distance_ = kept;
}

class ZoomFactor {
public:
    static void registerCvar() {
        cvar_ = CVar::reg{}("cameraDistanceMaxZoomFactor", nullptr, 0, "1", nullptr, 0, false, nullptr, false);
        if (cvar_ == nullptr) { return; }
        cvar_->flags_ = static_cast<CVar::CVarFlags>(cvar_->flags_ & ~CVar::eCvarArchive);
        cvar_->handler_ = &onSet;
    }

    static CVar* refreshed() {
        const CVar* factor = CGCamera::distance_max_factor_cvar;
        const CVar* max = CGCamera::distance_max_cvar;
        if (cvar_ != nullptr && factor != nullptr && max != nullptr) {
            const double distance = CGCamera::clampZoomMax(number(factor) * number(max));
            cvar_->set(luaNumber(distance / kUnitYards).c_str(), true, false, false, false);
        }
        return cvar_;
    }

private:
    static constexpr double kUnitYards = 15.0;

    static double number(const CVar* c) { return c->str_ != nullptr ? std::strtod(c->str_, nullptr) : 0.0; }

    static std::string luaNumber(double value) { return std::format("{:.14g}", value); }

    static int onSet(CVar*, const char*, const char* value, void*) {
        CVar* factor = CGCamera::distance_max_factor_cvar;
        CVar* max = CGCamera::distance_max_cvar;
        if (value != nullptr && factor != nullptr && max != nullptr) {
            if (!(number(max) > 0.0)) { max->setValue("15", 1, 0, 0, 1); }
            if (const double distance_max = number(max); distance_max > 0.0) {
                factor->setValue(
                    luaNumber(std::strtod(value, nullptr) * kUnitYards / distance_max).c_str(), 1, 0, 0, 1);
            }
        }
        refreshed();
        return 0;  // refreshed() stored the value
    }

    static inline CVar* cvar_ = nullptr;
};

camera_action_cam::MotionState motionState(const CGCamera* camera, CGCamera::Motion motion) {
    return {
        .flags = camera->motion_flags_,
        .start = camera->motion_start_time_[motion],
        .stop = camera->motion_stop_time_[motion],
        .end = camera->motion_end_time_[motion],
        .speed = camera->motion_speed_[motion]
    };
}

void setMotionState(CGCamera* camera, CGCamera::Motion motion, const camera_action_cam::MotionState& m) {
    camera->motion_flags_ = static_cast<CGCamera::MotionFlags>(m.flags);
    camera->motion_start_time_[motion] = m.start;
    camera->motion_stop_time_[motion] = m.stop;
    camera->motion_end_time_[motion] = m.end;
    camera->motion_speed_[motion] = m.speed;
}

// retail's UpdateMotion moves only the zoom target, 3.3.5a's moves distance_ with it
HOOKKIT_BIND(CGCamera::updateMotion_hook, [](CGCamera* self, uint32_t time) {
    if (!retailMotions(self)) {
        self->updateMotion(time);
    } else {
        const float move_speed = CGCamera::distance_move_speed_cvar->float_value_;
        const auto step = [&](CGCamera::Motion motion) {
            return camera_action_cam::zoomMotionStep(self->motion_flags_, motion, self->motion_start_time_[motion],
                self->motion_stop_time_[motion], self->motion_end_time_[motion], time, move_speed,
                self->motion_speed_[motion]);
        };
        const std::optional<double> in = step(CGCamera::eMotionIn);
        const std::optional<double> out = step(CGCamera::eMotionOut);
        const float target = self->smooth_distance_.target;
        withDistance(self, self->distance_, [&] { self->updateMotion(time); });  // its distance_ move undone
        if (in || out) {
            const camera_action_cam::ZoomRange range{self->zoomMinDistance(), self->zoomMaxDistance(), zoomKnee(self)};
            const float retail = camera_action_cam::zoomMotions(target, in, out, range, true);
            if (retail != camera_action_cam::zoomMotions(target, in, out, range, false)) {
                self->smooth_distance_.target = retail;
            }
        }
    }
});

void zoom(CGCamera* camera, CGCamera::Motion motion, float distance, uint32_t time, float duration) {
    if (!retailMotions(camera)) {
        if (motion == CGCamera::eMotionIn) {
            camera->zoomIn(distance, time, duration);
        } else {
            camera->zoomOut(distance, time, duration);
        }
        return;
    }
    if ((camera->flags_ & CGCamera::eFlagZoomLocked) != 0) { return; }
    const auto [ms, speed] =
        camera_action_cam::zoomTiming(distance, duration, CGCamera::distance_move_speed_cvar->float_value_);
    const CGCamera::Motion other = motion == CGCamera::eMotionIn ? CGCamera::eMotionOut : CGCamera::eMotionIn;
    const uint32_t other_running = 1u << (2u * other);
    if ((camera->motion_flags_ & other_running) != 0) {
        camera->motion_stop_time_[other] = time;
        camera->motion_flags_ = static_cast<CGCamera::MotionFlags>(camera->motion_flags_ | (other_running << 1));
    }
    camera_action_cam::MotionState m = motionState(camera, motion);
    camera_action_cam::startMotion(m, motion, time, speed, ms, true);
    setMotionState(camera, motion, m);
}

HOOKKIT_BIND(CGCamera::zoomIn_hook, [](CGCamera* self, float distance, uint32_t time, float duration) {
    zoom(self, CGCamera::eMotionIn, distance, time, duration);
});

HOOKKIT_BIND(CGCamera::zoomOut_hook, [](CGCamera* self, float distance, uint32_t time, float duration) {
    zoom(self, CGCamera::eMotionOut, distance, time, duration);
});

template <typename Engine, CGCamera::Motion Motion>
int moveViewStart(LuaState* l) {
    const auto timeout = static_cast<float>(lua::optNumber(l, 2, 0.0));
    if (timeout < 0.0f) { lua::argError(l, 2, "timeout cannot be negative"); }
    const bool extend = lua::toBoolean(l, 3);
    const float speed = lua::isNumeric(l, 1) ? static_cast<float>(lua::toNumber(l, 1)) : 1.0f;
    const uint32_t duration = camera_action_cam::moveViewDuration(timeout);
    CGCamera* camera = CGCamera::get{}();
    const bool locked = camera == nullptr || (camera->flags_ & CGCamera::eFlagZoomLocked) != 0;
    if (duration == 0 && !extend) {
        // retail's StartMotion drops a restarted motion's stop, 3.3.5a's inline start keeps it
        if (!locked && retailMotions(camera)) {
            const uint32_t flags = camera_action_cam::restartedMotionFlags(camera->motion_flags_, Motion);
            if (flags != camera->motion_flags_) {
                camera->motion_flags_ = static_cast<CGCamera::MotionFlags>(flags);
                camera->motion_stop_time_[Motion] = 0;
            }
        }
        return Engine{}(l);
    }
    if (locked) { return 0; }
    camera_action_cam::MotionState m = motionState(camera, Motion);
    camera_action_cam::startMotion(m, Motion, CGInputControl::input_event_time, speed, duration, extend);
    setMotionState(camera, Motion, m);
    return 0;
}

HOOKKIT_BIND(CGCamera::moveViewInStart_hook, &moveViewStart<CGCamera::moveViewInStart, CGCamera::eMotionIn>);
HOOKKIT_BIND(CGCamera::moveViewOutStart_hook, &moveViewStart<CGCamera::moveViewOutStart, CGCamera::eMotionOut>);
HOOKKIT_BIND(CGCamera::moveViewRightStart_hook, &moveViewStart<CGCamera::moveViewRightStart, CGCamera::eMotionRight>);
HOOKKIT_BIND(CGCamera::moveViewLeftStart_hook, &moveViewStart<CGCamera::moveViewLeftStart, CGCamera::eMotionLeft>);
HOOKKIT_BIND(CGCamera::moveViewUpStart_hook, &moveViewStart<CGCamera::moveViewUpStart, CGCamera::eMotionUp>);
HOOKKIT_BIND(CGCamera::moveViewDownStart_hook, &moveViewStart<CGCamera::moveViewDownStart, CGCamera::eMotionDown>);

// SetView's prologue sets the zoom target to distance_, which retail's doesn't
HOOKKIT_BIND(CGCamera::setView_hook, [](CGCamera* self, int32_t view, int32_t blend, int32_t transition) {
    camera_action_cam::CameraState* state = springOwner(self);
    if (state == nullptr) {
        self->setView(view, blend, transition);
        return;
    }
    const float target = self->smooth_distance_.target;
    const int32_t effective = camera_action_cam::setViewBlend(
        blend, std::cmp_equal(self->view_index_, view), (self->state_ & CGCamera::eStateViewModified) != 0);
    state->view_target = target;
    self->setView(view, blend, transition);
    state->view_target.reset();
    if (camera_action_cam::setViewKeepsTarget(effective, transition)) { self->smooth_distance_.target = target; }
});

// retail's SetDesiredDistance
HOOKKIT_BIND(CGCamera::smoothSetDistance_hook,
    [](CGCamera* self, float distance, float delay, float scale, uint32_t time) -> int32_t {
        const camera_action_cam::CameraState* state = springOwner(self);
        if (state == nullptr) { return CGCamera::smoothSetDistance{}(self, distance, delay, scale, time); }
        const auto [target, result] = camera_action_cam::setDesiredDistance(
            distance, state->view_target.value_or(self->smooth_distance_.target), self->distance_);
        self->smooth_distance_.target = target;
        self->smooth_distance_.rate = -1.0f;
        return result;
    });

// SetTelescope's zooms, which retail makes zoom target writes for the spring (whose telescope runs start at omega 20)
HOOKKIT_BIND(
    CGCamera::startSmoothDistance_hook, [](CGCamera* self, float distance, float duration, uint32_t start) -> int32_t {
        if (springOwner(self) == nullptr) { return CGCamera::startSmoothDistance{}(self, distance, duration, start); }
        if (std::fabs(distance - self->smooth_distance_.target) < 0.001f) { return 0; }
        self->smooth_distance_.target = distance;
        return 1;
    });

// a seat change reads distance_ as the zoom value where retail reads the zoom target
HOOKKIT_BIND(CGUnit_C::vehiclePassengerUpdateWorldCameraState_hook,
    [](CGUnit_C* self, const VehicleRec* vehicle, const VehicleSeatRec* seat, uint32_t start, uint32_t end) {
        CGCamera* camera = CGCamera::get{}();
        camera_action_cam::CameraState* state = camera != nullptr ? springOwner(camera) : nullptr;
        if (state == nullptr) {
            self->vehiclePassengerUpdateWorldCameraState(vehicle, seat, start, end);
            return;
        }
        state->seat_distance = camera->distance_;
        withDistance(camera, camera->smooth_distance_.target,
            [&] { self->vehiclePassengerUpdateWorldCameraState(vehicle, seat, start, end); });
        state->seat_distance.reset();
    });

HOOKKIT_BIND(
    CGCamera::setVehicleZoomEnabled_hook, [](CGCamera* self, int32_t enabled, float duration, int32_t animate) {
        const camera_action_cam::CameraState* state = springOwner(self);
        if (state == nullptr || !state->seat_distance) {
            self->setVehicleZoomEnabled(enabled, duration, animate);
            return;
        }
        withDistance(self, *state->seat_distance, [&] { self->setVehicleZoomEnabled(enabled, duration, animate); });
    });

void seatZoomBound(CGCamera* camera, CGCamera::Flags flag, std::optional<float> distance) {
    const bool min = flag == CGCamera::eFlagSeatZoomMinOverride;
    float bound;
    if (distance) {
        camera->flags_ = static_cast<CGCamera::Flags>(camera->flags_ | flag);
        bound = *distance;
        (min ? camera->override_distance_min_ : camera->override_distance_max_) = bound;
    } else {
        camera->flags_ = static_cast<CGCamera::Flags>(camera->flags_ & ~flag);
        bound = min ? camera->zoomMinDistance() : static_cast<float>(camera->zoomMaxDistance());
    }
    const float target = camera->smooth_distance_.target;
    if (min ? bound > target : bound < target) {
        withDistance(camera, target, [&] { camera->zoomToDistance(bound, frame_time::cur_time_ms, 0.0f, 0); });
    }
}

HOOKKIT_BIND(CGCamera::setVehicleSeatZoomMinDistance_hook, [](CGCamera* self, float distance) {
    if (springOwner(self) == nullptr) {
        self->setVehicleSeatZoomMinDistance(distance);
        return;
    }
    seatZoomBound(self, CGCamera::eFlagSeatZoomMinOverride, distance);
});

HOOKKIT_BIND(CGCamera::setVehicleSeatZoomMaxDistance_hook, [](CGCamera* self, float distance) {
    if (springOwner(self) == nullptr) {
        self->setVehicleSeatZoomMaxDistance(distance);
        return;
    }
    seatZoomBound(self, CGCamera::eFlagSeatZoomMaxOverride, distance);
});

HOOKKIT_BIND(CGCamera::setVehicleSeatZoomMinDistanceToDefault_hook, [](CGCamera* self) {
    if (springOwner(self) == nullptr) {
        self->setVehicleSeatZoomMinDistanceToDefault();
        return;
    }
    seatZoomBound(self, CGCamera::eFlagSeatZoomMinOverride, std::nullopt);
});

HOOKKIT_BIND(CGCamera::setVehicleSeatZoomMaxDistanceToDefault_hook, [](CGCamera* self) {
    if (springOwner(self) == nullptr) {
        self->setVehicleSeatZoomMaxDistanceToDefault();
        return;
    }
    seatZoomBound(self, CGCamera::eFlagSeatZoomMaxOverride, std::nullopt);
});
}  // namespace

void smoothTarget(CGCamera* camera, CGObject_C* target, uint32_t time, camera_action_cam::CameraState& state) {
    camera_action_cam::ZoomSpring& spring = state.zoom_spring;
    const bool requested = zoomSpringRequested(camera, state);
    if (!spring.owns && !requested) {
        camera->updateTargetSmoothing(target, time);
        return;
    }
    spring.observe(camera->distance_);
    camera->state_ = static_cast<CGCamera::State>(camera->state_ & ~CGCamera::eStateSmoothDistance);
    camera->updateTargetSmoothing(target, time);
    const float desired_distance = camera->smooth_distance_.target;
    const float scale = target->scale_ * target->scale_modifier_;
    spring.update(requested ? camera_action_cam::zoomSpringTarget(desired_distance, scale) : desired_distance,
        desired_distance, camera->isTelescope(), kSettings->distance_rate_mult, frame_time::cur_time_ms,
        frame_time::tick_time_sec);
    camera->distance_ = spring.distance.value;
    if (!requested && spring.atRest(desired_distance)) { spring.owns = false; }
}

void initializeZoom(hookkit::HookTransaction& tx) {
    auto& cvars = *extensions::console::kCvarRegistry;
    // retail's cameraZoomSpeed is the renamed cameraDistanceMoveSpeed, default 20 (an explicitly set value is kept)
    static constexpr auto kZoomSpeedDefault = "20";
    tx.forceWrite<const char*>(CGCamera::kDistanceMoveSpeedDefaultArg, kZoomSpeedDefault);
    cvars.alias("cameraZoomSpeed", [] { return CGCamera::distance_move_speed_cvar; });
    cvars.alias("cameraDistanceMaxZoomFactor", &ZoomFactor::refreshed);
    extensions::console::kOnCvarsLoaded->add(&ZoomFactor::registerCvar);

    tx.attach(CGCamera::updateMotion_hook{}, CGCamera::zoomIn_hook{}, CGCamera::zoomOut_hook{},
        CGCamera::moveViewInStart{}, CGCamera::moveViewOutStart{}, CGCamera::moveViewRightStart{},
        CGCamera::moveViewLeftStart{}, CGCamera::moveViewUpStart{}, CGCamera::moveViewDownStart{},
        CGCamera::setView_hook{}, CGCamera::smoothSetDistance{}, CGCamera::startSmoothDistance{},
        CGUnit_C::vehiclePassengerUpdateWorldCameraState_hook{}, CGCamera::setVehicleZoomEnabled_hook{},
        CGCamera::setVehicleSeatZoomMinDistance_hook{}, CGCamera::setVehicleSeatZoomMaxDistance_hook{},
        CGCamera::setVehicleSeatZoomMinDistanceToDefault_hook{},
        CGCamera::setVehicleSeatZoomMaxDistanceToDefault_hook{});
}
}  // namespace camera
