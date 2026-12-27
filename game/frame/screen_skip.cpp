#include "frame/screen_skip.h"

#include "core.h"

#include <lucent/log.h>

namespace tekken3::frame {

bool ScreenSkip::vsCardUp(Core &core) {
  return core.mem_r16(kMode) == kFightMode && core.mem_r16(kPhase) == kVsHold;
}

void ScreenSkip::apply(Machine &machine) const {
  if (machine.read16(kMode) != kFightMode || machine.read16(kPhase) != kVsHold) {
    return;
  }
  const std::uint16_t edges = machine.read16(kPadEdges) | machine.read16(kPadEdges + 2u);
  if ((edges & kStartEdge) == 0) {
    return;
  }
  machine.write16(kPhase, kVsLeave);
  lucent::info("tekken3-skip", "Start leaves the VS screen");
}

} // namespace tekken3::frame
