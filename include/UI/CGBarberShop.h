#pragma once

#include <cstdint>

namespace barber_shop {
inline auto& enabled = *reinterpret_cast<uint8_t*>(0x00BD19B8);
inline auto& min_camera_distance = *reinterpret_cast<float*>(0x00ACC788);
}  // namespace barber_shop
