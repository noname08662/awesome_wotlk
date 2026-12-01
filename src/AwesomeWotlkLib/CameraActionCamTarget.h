#pragma once

#include <bitset>
#include <cmath>
#include <cstdint>
#include <optional>
#include <span>

#include "CameraActionCamMath.h"

namespace camera_action_cam {
inline float selectionRadius(float extent_x, float extent_y, float true_scale) {
    if (!(std::fabs(extent_x) >= kNonZero) && !(std::fabs(extent_y) >= kNonZero)) { return 1.2f; }
    const float scaled = (true_scale * std::sqrt(extent_x * extent_x + extent_y * extent_y)) * 0.5f;
    float radius = std::sqrt(scaled);
    if (scaled > 1.2f) { radius += std::sqrt(scaled - 1.2f) * (scaled - 1.2f) * 0.15f; }
    return radius;
}

// retail UpdateMotion's zoom knee: below it a zoom in drops to first person and a zoom out ends at it
inline float zoomKnee(float radius) { return std::min(clampRadius(radius), 1.5f); }

// AnimationData ids
inline constexpr uint32_t kAnimStand = 0;
inline constexpr uint32_t kAnimClosed = 147;
inline constexpr uint32_t kAnimHold = 158;
inline constexpr uint32_t kNoSequence = 0xFFFF;

// an M2 bounds box in model space
struct ModelBox {
    float min_x, min_y, min_z;
    float max_x, max_y, max_z;

    [[nodiscard]]
    bool isOrdered() const {
        return max_x >= min_x && max_y >= min_y && max_z >= min_z;
    }
};

template <typename Seq>
uint32_t findSequenceIndex(uint32_t id, std::span<const uint16_t> hash, std::span<const Seq> sequences) {
    const auto hash_count = hash.size();
    const auto count = static_cast<uint32_t>(sequences.size());
    if (hash_count == 0) {
        for (uint32_t index = 0; index < count; ++index) {
            if (sequences[index].id == id) { return index; }
        }
        return kNoSequence;
    }
    uint32_t slot = id % hash_count;
    uint32_t index = hash[slot];
    for (uint32_t step = 1; index != kNoSequence; ++step) {
        if (index >= count || step > 6u * hash_count) { return kNoSequence; }
        if (sequences[index].id == id) { return index; }
        slot = (slot + step * step) % hash_count;
        index = hash[slot];
    }
    return kNoSequence;
}

// retail M2_ResolveSequenceFallback without a parent skeleton
template <typename Has, typename Fallback>
uint32_t resolveSequenceId(uint32_t id, const Has& has, const Fallback& fallback, uint32_t count, uint32_t first_id) {
    std::bitset<0x74A> visited;
    while (!has(id)) {
        const std::optional<uint32_t> next = id < visited.size() ? fallback(id) : std::nullopt;
        if (id >= visited.size() || visited[id] || !next || *next == id) {
            if (has(kAnimStand)) { return kAnimStand; }
            if (has(kAnimClosed)) { return kAnimClosed; }
            return count != 0 ? first_id : kNoSequence;
        }
        visited[id] = true;
        id = *next;
    }
    return id;
}

inline float footprintSize(bool loaded, const ModelBox* sequence, const ModelBox& file, float t) {
    if (!loaded) { return 1.0f; }
    const ModelBox box = sequence != nullptr ? *sequence : ModelBox{};
    float width = 1.0f;
    float depth = 1.0f;
    if (box.isOrdered()) {
        width = box.max_x - box.min_x;
        depth = box.max_y - box.min_y;
    } else if (file.max_x >= file.min_x || file.max_y >= file.min_y || file.max_z >= file.min_z) {
        width = file.max_x - file.min_x;
        depth = file.max_y - file.min_y;
    }
    const float smaller = depth < width ? depth : width;
    const float larger = depth > width ? depth : width;
    const float blend = clamp01(t);
    return (1.0f - blend) * smaller + blend * larger;
}

// a game object's height until a model loads (retail's base object constructor)
inline constexpr float kObjectHeightDefault = 1.0f;

inline float sequenceTopZ(bool loaded, const ModelBox* sequence, const ModelBox& file) {
    if (!loaded) { return 0.0f; }
    const ModelBox box = sequence != nullptr ? *sequence : ModelBox{};
    if (box.isOrdered()) { return box.max_z; }
    // ucomiss: NaN compares equal
    const auto same = [](float a, float b) { return a == b || std::isnan(a) || std::isnan(b); };
    const bool point = same(file.max_x, file.min_x) && same(file.max_y, file.min_y) && same(file.max_z, file.min_z);
    return point || !file.isOrdered() ? 0.0f : file.max_z;
}

inline float gameObjectSelectionRadius(float footprint, float true_scale) {
    const float extent = footprint - -footprint;
    return selectionRadius(extent, extent, true_scale);
}

inline float corpseSelectionRadius(float bounds_radius, float true_scale, const ModelBox* geo_box) {
    const float half = bounds_radius * 0.5f;
    const float sphere = true_scale * half;
    if (geo_box == nullptr) { return sphere; }
    const float box = selectionRadius(geo_box->max_x - geo_box->min_x, geo_box->max_y - geo_box->min_y, true_scale);
    return clampRadius(box) * 0.75f + sphere * 0.25f;
}
}  // namespace camera_action_cam
