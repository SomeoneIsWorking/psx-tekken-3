// Guest integer arithmetic the widescreen ports reproduce bit for bit.
#pragma once

#include "core.h"

#include <cstdint>

namespace tekken3::widescreen {

inline std::int32_t s32(Core &core, std::uint32_t address) {
  return static_cast<std::int32_t>(core.mem_r32(address));
}

// MIPS MULT's low word.
inline std::int32_t mul32(std::int32_t a, std::int32_t b) {
  return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) * static_cast<std::uint32_t>(b));
}

// The guest's 4096-step sine and cosine tables (one turn is 0x1000), 1.0 at 4096.
inline constexpr std::uint32_t kSinTable = 0x8001E8C4u;
inline constexpr std::uint32_t kCosTable = 0x8001F0C4u;

inline std::int16_t sine(Core &core, std::uint32_t angle) {
  return static_cast<std::int16_t>(core.mem_r16(kSinTable + (angle & 0xFFFu) * 2u));
}

inline std::int16_t cosine(Core &core, std::uint32_t angle) {
  return static_cast<std::int16_t>(core.mem_r16(kCosTable + (angle & 0xFFFu) * 2u));
}

} // namespace tekken3::widescreen
