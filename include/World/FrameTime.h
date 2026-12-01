#pragma once

#include <cstdint>

namespace frame_time {
inline auto& tick_time_fixed = *reinterpret_cast<int32_t*>(0x00CD7698);  // tick time in weather fixed point
inline auto& tick_time_sec = *reinterpret_cast<float*>(0x00CD76A0);      // last frame's elapsed seconds
inline auto& cur_time_sec = *reinterpret_cast<float*>(0x00CD76A4);
inline auto& tick_time_ms = *reinterpret_cast<uint32_t*>(0x00CD76A8);
inline auto& cur_time_ms = *reinterpret_cast<uint32_t*>(0x00CD76AC);
}  // namespace frame_time
