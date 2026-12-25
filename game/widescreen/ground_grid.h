// The ground tile grid (FUN_80048FF8): its per-quad horizontal reject widened to the canvas columns, and the grid one
// width to each side drawn into the margins, where the canvas sees past its sides.
#pragma once

#include "guest_widescreen_projection.h"

class Core;

namespace tekken3::widescreen {

class GroundGrid final {
public:
  void install(Core &core) const;

private:
  static void groundGridOverride(Core *core);
  static void originalGroundGrid(Core *core);
  static void submit(Core &core, int leftColumn, int rightColumn);
};

} // namespace tekken3::widescreen
