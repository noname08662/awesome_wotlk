#pragma once

#include <hookkit/transaction.h>

#include <cmath>
#include <cstdint>

#include "include/M2/CM2Model.h"
#include "include/M2/CM2Scene.h"
#include "include/Map/CMapDoodadDef.h"

namespace camera::indirect {
// the port's hit flag: a ray that passes the faded models
inline constexpr uint32_t kPassFadedRay = 0x8000000;

// a model's fade state, behind a pointer in CM2Model's padding at 0x7C
class CM2ModelExt : public CM2Model {
public:
    struct FadeState {
        enum class Phase : uint8_t { eIdle, eFading, eCurrent };

        CM2ModelExt* fade_next = nullptr;
        float original_alpha = 0.0f;
        uint32_t grace_timer = 0;
        Phase phase = Phase::eIdle;
    };

    static CM2ModelExt* of(CM2Model* model) { return reinterpret_cast<CM2ModelExt*>(model); }

    [[nodiscard]]
    FadeState& fade() const {
        return *static_cast<FadeState*>(_alignment7C);
    }

    void fadeCreate() { _alignment7C = new FadeState{}; }

    void fadeDestroy() {
        delete &fade();
        _alignment7C = nullptr;
    }

    void stepAlphaTo(float target) { fade_alpha_ += (target - fade_alpha_) * 0.25f; }

    // true once back at the original alpha: one step of the ease, or at once without step
    bool restoreAlpha(bool step) {
        const float original_alpha = fade().original_alpha;
        if (step) {
            stepAlphaTo(original_alpha);
            if (std::fabs(fade_alpha_ - original_alpha) >= 0.01f) { return false; }
        }
        fade_alpha_ = original_alpha;
        return true;
    }
};

// the scene's fade list, kept in its last hit doodad def slot (raycastModelsHit_site moves the real owner to raw_def)
class CM2SceneExt : public CM2Scene {
public:
    struct FadeState {
        CM2ModelExt* fade_list = nullptr;
        CM2ModelExt* pending_hit = nullptr;
        CMapBaseObj* raw_def = nullptr;
        int active_fade_count = 0;
        float actual_hit_dist = 1.0f;

        void push(CM2ModelExt* model) {
            CM2ModelExt::FadeState& state = model->fade();
            state.fade_next = fade_list;
            state.original_alpha = model->fade_alpha_;
            state.phase = CM2ModelExt::FadeState::Phase::eFading;
            fade_list = model;
            ++active_fade_count;
        }

        void unlink(CM2ModelExt* prev, CM2ModelExt* node) {
            CM2ModelExt::FadeState& state = node->fade();
            if (prev != nullptr) {
                prev->fade().fade_next = state.fade_next;
            } else {
                fade_list = state.fade_next;
            }
            state.fade_next = nullptr;
            state.phase = CM2ModelExt::FadeState::Phase::eIdle;
            --active_fade_count;
        }

        void remove(CM2ModelExt* model) {
            CM2ModelExt* prev = nullptr;
            for (CM2ModelExt* node = fade_list; node != nullptr; prev = node, node = node->fade().fade_next) {
                if (node == model) {
                    unlink(prev, node);
                    return;
                }
            }
        }

        void clear() {
            for (CM2ModelExt* model = fade_list; model != nullptr;) {
                CM2ModelExt::FadeState& state = model->fade();
                CM2ModelExt* next = state.fade_next;
                model->restoreAlpha(false);
                state = CM2ModelExt::FadeState{};
                model = next;
            }
            *this = FadeState{};
        }
    };

    static CM2SceneExt* of(CM2Scene* scene) { return reinterpret_cast<CM2SceneExt*>(scene); }

    [[nodiscard]]
    FadeState& fade() const {
        return *reinterpret_cast<FadeState*>(last_hit_doodad_def_);
    }

    void fadeCreate() { last_hit_doodad_def_ = reinterpret_cast<CMapDoodadDef*>(new FadeState{}); }

    // the listed models go back to idle first, so one freed after the scene doesn't reach for its list
    void fadeDestroy() {
        auto* state = reinterpret_cast<FadeState*>(last_hit_doodad_def_);
        if (state == nullptr) { return; }
        state->clear();
        delete state;
        last_hit_doodad_def_ = nullptr;
    }
};

// held while the position offset sweep's ray runs
class SweepRay {
public:
    SweepRay() { active_ = true; }

    ~SweepRay() { active_ = false; }

    SweepRay(const SweepRay&) = delete;
    SweepRay& operator=(const SweepRay&) = delete;
    SweepRay(SweepRay&&) = delete;
    SweepRay& operator=(SweepRay&&) = delete;

    static bool passes(CM2Model* model) {
        using Phase = CM2ModelExt::FadeState::Phase;
        const Phase phase = CM2ModelExt::of(model)->fade().phase;
        return active_ ? phase != Phase::eIdle : phase == Phase::eCurrent;
    }

private:
    static inline bool active_ = false;
};

bool enabled();
void initialize(hookkit::HookTransaction& tx);
}  // namespace camera::indirect
