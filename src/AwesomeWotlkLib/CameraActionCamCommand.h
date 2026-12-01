#pragma once

#include <algorithm>
#include <array>
#include <format>
#include <ranges>
#include <string>
#include <string_view>

namespace camera_action_cam {
// in retail's order; nameplateOtherAtBase is NamePlates.cpp's
inline constexpr std::array<const char*, 6> kActionCamCVars{"test_cameraDynamicPitch", "test_cameraOverShoulder",
    "test_cameraTargetFocusEnemyEnable", "test_cameraTargetFocusInteractEnable", "test_cameraHeadMovementStrength",
    "nameplateOtherAtBase"};

struct ActionCamPreset {
    const char* name;
    const char* desc;
    std::array<const char*, 6> values;
};

// retail s_actionCamPresets ("default": the cvar defaults, as retail means to format them)
inline constexpr std::array<ActionCamPreset, 13> kActionCamPresets{{
    {"default", "Default ActionCam settings", {"0", "0", "0", "0", "0", "0"}},
    {"on", "ActionCam", {"1", "1", "0", "1", "1", "0"}},
    {"off", "Disable action cam features", {"0", "0", "0", "0", "0", "0"}},
    {"basic", "Basic ActionCam", {"1", "0", "0", "0", "0", "0"}},
    {"full", "All action cam features on", {"1", "1", "1", "1", "1", "0"}},
    {"focusOff", "disable target focusing", {nullptr, nullptr, "0", "0", nullptr, nullptr}},
    {"focusInteract", "enable interact target focusing", {nullptr, nullptr, "0", "1", nullptr, nullptr}},
    {"focusEnemy", "enable enemy target focusing", {nullptr, nullptr, "1", "0", nullptr, nullptr}},
    {"focusAll", "enable all target focusing", {nullptr, nullptr, "1", "1", nullptr, nullptr}},
    {"headMove", "enable head movement", {nullptr, nullptr, nullptr, nullptr, "1", nullptr}},
    {"lowHeadMove", "enable head movement only while moving", {nullptr, nullptr, nullptr, nullptr, "0.5", nullptr}},
    {"noHeadMove", "disable head movement", {nullptr, nullptr, nullptr, nullptr, "0", nullptr}},
    {"heavyHeadMove", "heavy head movement", {nullptr, nullptr, nullptr, nullptr, "2", nullptr}},
}};

inline const ActionCamPreset* findActionCamPreset(const char* arguments) {
    if (arguments == nullptr || *arguments == '\0') { return nullptr; }
    const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c; };
    const auto it = std::ranges::find_if(kActionCamPresets, [&](const ActionCamPreset& preset) {
        return std::ranges::equal(std::string_view(arguments), std::string_view(preset.name), {}, lower, lower);
    });
    return it != kActionCamPresets.end() ? &*it : nullptr;
}

template <typename Line>
void actionCamHelp(const Line& line) {
    line(std::string("========================================"));
    line(std::string("Syntax: ActionCam [option]"));
    line(std::string("Action Camera [option] options:"));
    for (const ActionCamPreset& preset : std::views::reverse(kActionCamPresets)) {
        line(std::format("{:>12} - {}", preset.name, preset.desc));
    }
}

inline std::string actionCamSetMessage(const ActionCamPreset& preset) {
    return std::format("ACTION Camera set to '{}' - '{}'", preset.name, preset.desc);
}
}  // namespace camera_action_cam
