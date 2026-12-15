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

} // namespace tekken3::widescreen
