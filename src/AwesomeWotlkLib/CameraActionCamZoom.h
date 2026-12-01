#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>

#include "CameraActionCamMath.h"

namespace camera_action_cam {
struct ZoomRun {
    static constexpr float kEpsilon = 0.01f;

    uint32_t start_ms = 0;  // 0: no run
    float seed = 0.0f;

    [[nodiscard]]
    bool active() const {
        return start_ms != 0;
    }

    // this frame's omega; with no run going, one starts now from gap (|zoom target - distance_|)
    float omega(float gap, bool telescope, float rate_mult, uint32_t now_ms) {
        if (start_ms == 0) {
            start_ms = now_ms;
            if (telescope) {
                seed = 20.0f;
            } else if (gap > rate_mult) {
                const float t = clamp01((gap - rate_mult) / (rate_mult * 10.0f - rate_mult));
                seed = (1.0f - t) * 10.0f + t * 1.5f;
            } else {
                seed = 30.0f;
            }
        }
        // a run started at time 0 doesn't count as one, as in retail
        if (start_ms == 0) { return seed; }
        const float elapsed = static_cast<float>(now_ms - start_ms) * 0.001f;
        return std::min(elapsed * elapsed * (rate_mult * 5.0f) + seed, rate_mult * 15.0f);
    }

    void end() {
        start_ms = 0;
        seed = 0.0f;
    }
};

inline float zoomSpringTarget(float desired_distance, float scale) {
    return scale * desired_distance * 0.25f + (1.0f - 0.25f) * desired_distance;
}

struct ZoomSpring {
    Chaser distance;
    ZoomRun run;
    bool owns = false;

    void observe(float engine_distance) {
        if (owns && !(std::fabs(engine_distance - distance.value) >= kNonZero)) { return; }
        owns = true;
        distance = Chaser{engine_distance};
        run.end();
    }

    // retail UpdateTargetSmoothing's distance block, chasing target
    void update(float target, float desired_distance, bool telescope, float rate_mult, uint32_t now_ms, float dt) {
        if (std::fabs(distance.value - target) < kNonZero) { return; }
        const float gap = std::fabs(desired_distance - distance.value);
        const float omega = run.omega(gap, telescope, rate_mult, now_ms);
        if (distance.chase(target, omega, dt, ZoomRun::kEpsilon)) { run.end(); }
    }

    [[nodiscard]]
    bool atRest(float desired_distance) const {
        return !run.active() && std::fabs(distance.value - desired_distance) < kNonZero;
    }
};

inline std::optional<double> zoomMotionStep(uint32_t motion_flags, uint32_t motion, uint32_t start, uint32_t stop,
    uint32_t end, uint32_t time, float move_speed, float motion_speed) {
    const uint32_t active = 1u << (2u * motion);
    if ((motion_flags & active) == 0) { return std::nullopt; }
    bool stopped = (motion_flags & (active << 1)) != 0;
    if (end != 0 && static_cast<int32_t>(time - end) >= 0) {
        stop = end;
        stopped = true;
    }
    uint32_t elapsed;
    if (stopped) {
        const auto ran = static_cast<int32_t>(stop - start);
        elapsed = ran < 0 ? 0u : static_cast<uint32_t>(ran);
    } else {
        elapsed = time - start;
        if (static_cast<int32_t>(elapsed) < 0) { return std::nullopt; }
    }
    return static_cast<double>(move_speed) * static_cast<double>(motion_speed) * static_cast<double>(elapsed) *
        static_cast<double>(0.001f);
}

inline uint32_t restartedMotionFlags(uint32_t motion_flags, uint32_t motion) {
    return motion_flags & ~(2u << (2u * motion));
}

struct MotionState {
    uint32_t flags;
    uint32_t start;
    uint32_t stop;
    uint32_t end;  // 0: none
    float speed;
};

inline void startMotion(MotionState& m, uint32_t motion, uint32_t time, float speed, uint32_t duration, bool extend) {
    const uint32_t running = 1u << (2u * motion);
    if (extend && m.end != 0 && (m.flags & running) != 0) {
        m.end += duration;
    } else {
        m.end = duration != 0 ? time + duration : 0;
    }
    if (const uint32_t restarted = restartedMotionFlags(m.flags, motion); restarted != m.flags) {
        m.flags = restarted;
        m.stop = 0;
    }
    if ((m.flags & running) == 0) {
        m.flags |= running;
        m.start = time;
    }
    m.speed = speed;
}

inline uint32_t truncLow32(float x) {
    if (!(x >= -0x1p63f && x < 0x1p63f)) { return 0; }
    return static_cast<uint32_t>(static_cast<int64_t>(x));
}

struct ZoomTiming {
    uint32_t ms;
    float speed;
};

inline ZoomTiming zoomTiming(float distance, float duration, float move_speed) {
    if (duration > 0.0f) {
        const float ms = duration * 1000.0f;
        const float speed = static_cast<float>(truncLow32(distance * 1000.0f)) / (ms * move_speed);
        return {.ms = std::max(truncLow32(ms), 1u), .speed = speed};
    }
    return {.ms = std::max(truncLow32(distance * 1000.0f / move_speed), 1u), .speed = 1.0f};
}

inline uint32_t moveViewDuration(float timeout) { return truncLow32(timeout * 1000.0f); }

struct ZoomRange {
    float min;
    double max;  // a product of two floats on the x87, unrounded
    float knee;
};

inline float zoomMotions(float target, const std::optional<double>& in, const std::optional<double>& out,
    const ZoomRange& range, bool retail) {
    if (in) {
        const double moved = static_cast<double>(target) - *in;
        if (retail && *in > 0.0 && range.min < range.knee && moved < range.knee) {
            target = 0.0f;
        } else {
            target = moved < range.min ? range.min : static_cast<float>(moved);
        }
    }
    if (out) {
        const double moved = *out + static_cast<double>(target);
        if (moved > range.max) {
            target = static_cast<float>(range.max);
        } else if (retail && *out > 0.0 && moved < range.knee) {
            target = range.knee + 1.1920929e-7f;
        } else {
            target = static_cast<float>(moved);
        }
    }
    return target;
}

struct DesiredDistance {
    float target;
    int32_t result;
};

inline DesiredDistance setDesiredDistance(float distance, float desired_distance, float current) {
    if (std::fabs(distance - desired_distance) >= 0.001f) { return {distance, 1}; }
    return {.target = desired_distance, .result = std::fabs(current - distance) >= 0.001f ? 1 : 0};
}

inline int32_t setViewBlend(int32_t blend, bool same_view, bool view_modified) {
    return same_view && !view_modified && blend != 0 ? 2 : blend;
}

inline bool setViewKeepsTarget(int32_t blend, int32_t transition) {
    if (blend == 1) { return false; }
    return blend != 2 || (transition != 0 && transition != 2);
}
}  // namespace camera_action_cam
