#pragma once

#include "frame/finite_frame.h"

#include <cstdint>

class Core;

namespace tekken3::frame {

// Start on a held screen retail gives no Start route, taken through that screen's own terminal transition at a field
// boundary. The VS screen: mode 8 phase 4 (FUN_80050428) holds the loaded fighters' card until 60 fields from phase
// 2, then stores phase 5; Start stores phase 5 at once.
class ScreenSkip {
public:
  static constexpr std::uint32_t kMode = 0x800AE204u;
  static constexpr std::uint32_t kPhase = 0x800AE224u;
  static constexpr std::uint16_t kFightMode = 8u;
  static constexpr std::uint16_t kVsHold = 4u;
  static constexpr std::uint16_t kVsLeave = 5u;
  // StartPressed (0x80050F38): the edge bit 0x800 of either pad's edge word, as the last body saw it.
  static constexpr std::uint32_t kPadEdges = 0x800ADF08u;
  static constexpr std::uint16_t kStartEdge = 0x800u;

  static bool vsCardUp(Core &core);
  void apply(Machine &machine) const;
};

} // namespace tekken3::frame
