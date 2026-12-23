#pragma once

#include <cstdint>

class Core;

namespace tekken3::widescreen {

// Tekken Ball's two charge gauges (FUN_800B49A8 in its overlay), which stand in the bottom corners at 4:3, moved to the
// drawn picture's bottom corners. The rest of a fight's display is one block around the timer and stays.
class BallGauges {
public:
  // Before a mode body: the override is there only while Tekken Ball's overlay is, whose address range other game types
  // use for other code.
  void follow(Core &core);

private:
  static void drawOverride(Core *core);

  bool installed_ = false;
};

} // namespace tekken3::widescreen
