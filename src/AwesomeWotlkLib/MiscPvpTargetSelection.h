#pragma once
// Prototype only. Caller supplies already-validated candidates and must not
// substitute this for client visibility, hostility, range or protected-action checks.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

namespace pvp_target_prototype {
struct Candidate { std::uint64_t guid; float distance_sq; bool narrow = true; };
// Full angle in degrees, centred on character facing; inclusive edges.
inline bool inForwardCone(float dx, float dy, float facing, float full_degrees) {
    const float length_sq = dx * dx + dy * dy;
    if (!std::isfinite(length_sq) || !std::isfinite(facing) || !std::isfinite(full_degrees)) return false;
    if (length_sq == 0.0f) return true; // overlapping units have no defined bearing
    full_degrees = (std::clamp)(full_degrees, 0.0f, 360.0f);
    if (full_degrees >= 360.0f) return true;
    constexpr float kPi = 3.14159265358979323846f;
    const float cos_half = std::cos(full_degrees * kPi / 360.0f);
    const float dot = dx * std::cos(facing) + dy * std::sin(facing);
    return dot >= cos_half * std::sqrt(length_sq) - 1e-6f * std::sqrt(length_sq);
}
// The narrow cone remains valid at every distance; the close cone adds
// candidates inside its range. Distance is squared 3D centre-to-centre.
inline bool inTargetCones(float dx, float dy, float facing, float distance_sq,
    float narrow_degrees, float close_degrees, float close_range) {
    if (!std::isfinite(distance_sq) || distance_sq < 0 || !std::isfinite(close_range) || close_range < 0) return false;
    return inForwardCone(dx, dy, facing, narrow_degrees) ||
        (distance_sq <= close_range * close_range && inForwardCone(dx, dy, facing, close_degrees));
}
// GUIDs are unique. Re-sorts on each keypress; movement can change the order.
// Narrow-first ranks all narrow-cone candidates before close-only candidates.
// With no eligible current target, both directions start with the first.
inline std::uint64_t select(std::span<const Candidate> input, std::uint64_t current, bool reverse, bool narrow_first = false) {
    std::vector<Candidate> candidates;
    for (auto c : input) if (c.guid && std::isfinite(c.distance_sq) && c.distance_sq >= 0) candidates.push_back(c);
    std::sort(candidates.begin(), candidates.end(), [=](auto a, auto b) {
        if (narrow_first && a.narrow != b.narrow) return a.narrow;
        return a.distance_sq != b.distance_sq ? a.distance_sq < b.distance_sq : a.guid < b.guid;
    });
    if (candidates.empty()) return 0;
    auto it = std::find_if(candidates.begin(), candidates.end(), [=](auto c) { return c.guid == current; });
    if (it == candidates.end()) return candidates.front().guid;
    auto index = static_cast<std::size_t>(it - candidates.begin());
    index = reverse ? (index + candidates.size() - 1) % candidates.size() : (index + 1) % candidates.size();
    return candidates[index].guid;
}
}
