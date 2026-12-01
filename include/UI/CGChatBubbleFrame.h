#pragma once

#include <hookkit/hook.h>

#include <cmath>
#include <cstdint>

#include "BaseTypes.h"

#include "Lib/Storm.h"
#include "Math/Math.h"
#include "Math/Primitives.h"
#include "Widget/CSimpleFontString.h"
#include "Widget/CSimpleFrame.h"
#include "Widget/CSimpleTop.h"

class CGWorldFrame;

class CGChatBubbleFrame : public CSimpleFrame {
public:
    enum BubbleFlags : uint32_t {
        eBubbleFadingIn = 0x1,
        eBubbleFadingOut = 0x2,
        eBubbleRemoveAfterFade = 0x4,
        eBubbleNeedsSort = 0x8,
    };

    static constexpr float kEngineRange = 25.0f;
    static inline float engine_range_sq = 25.0f * 25.0f;
    // update's fade-in operand for that range squared; the float it reads is shared with footstep effects
    static constexpr uintptr_t kUpdateRangeSqRefAddr = 0x0056C5EB;

    // DDC
    static constexpr float kEngineMaxWidth = 0.2f;
    static inline float max_width = kEngineMaxWidth;
    static constexpr uintptr_t kInitializeMaxWidthRefAddr = 0x0056C8DD;

    static constexpr uintptr_t kNamePlateRemoveJzAddr = 0x00725737;
    static constexpr int32_t kFadeOutDelayMs = 250;

    TSLink<CGChatBubbleFrame> link_;
    CSimpleFontString* font_string_;
    BubbleFlags bubble_flags_;
    float screen_x_;
    float screen_y_;
    float screen_depth_;
    Vec3f world_position_;
    uint32_t show_time_;
    uint32_t fade_start_;
    int32_t duration_;
    guid_t unit_;
    float height_;
    uint8_t position_valid_;

    // unit, text, color
    HOOKKIT_HOOK(initialize, 0x0056C7F0, hookkit::Conv::eThiscall, void, CGChatBubbleFrame*, const guid_t*, const char*,
        const ColorBGRA<>*);
    HOOKKIT_HOOK(render, 0x0056C340, hookkit::Conv::eThiscall, void, CGChatBubbleFrame*, CGWorldFrame*);
    // parent
    HOOKKIT_HOOK_HANDLE(getNew, 0x0056CEA0, hookkit::Conv::eCdecl, CGChatBubbleFrame*, CSimpleFrame*);

    // 0x0056C1C0
    static int32_t computeDuration(const char* text, bool own) {
        if (text == nullptr || *text == '\0') { return 0; }
        const int32_t per_word = own ? 500 : 750;
        int32_t duration = per_word + (own ? 1000 : 2000);
        bool last_was_space = true;
        for (const char* c = text; *c != '\0'; ++c) {
            const bool space = *c == ' ' || *c == '\t';
            if (space && !last_was_space) { duration += per_word; }
            last_was_space = space;
        }
        return duration;
    }

    static bool timedOut(uint32_t show_time, int32_t duration, uint32_t now) {
        return static_cast<int32_t>(now - show_time) > duration + kFadeOutDelayMs;
    }

    void hold() { bubble_flags_ = static_cast<BubbleFlags>(bubble_flags_ & ~eBubbleFadingIn); }

    bool held() const { return alpha_self_ == 0 && (bubble_flags_ & eBubbleFadingIn) == 0; }

    void place(CLayoutFrame* layout, const Vec3f& screen) {
        const float ddc_per_unit = math::ddcPerUiUnit();
        const float x = CSimpleTop::roundToPixelWidth{}(screen.x);
        const float y = CSimpleTop::roundToPixelHeight{}(screen.y);
        const float depth = screen.z - layout->depth_;

        const bool move_x = std::fabs(x - screen_x_) >= ddc_per_unit;
        const bool move_y = std::fabs(y - screen_y_) >= ddc_per_unit;
        if (move_x || move_y) {
            if (move_x) { screen_x_ = x; }
            if (move_y) { screen_y_ = y; }
            font_string_->setPoint(
                CLayoutFrame::eAnchorBottom, layout, CLayoutFrame::eAnchorBottomleft, screen_x_, screen_y_, true);
        }
        if (std::fabs(depth - screen_depth_) >= ddc_per_unit) {
            screen_depth_ = depth;
            setFrameDepth(depth, 0);
        }
    }
};

static_assert(sizeof(CGChatBubbleFrame) == 0x2E0);
