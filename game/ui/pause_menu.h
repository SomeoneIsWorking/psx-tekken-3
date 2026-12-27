#pragma once

#include <cstdint>

class Core;

namespace tekken3::ui {

// The pause menu of a fight, PauseMenu 0x800780BC, with an OPTIONS row that opens the port's menu. The rows are the
// guest function's own otherwise: CANCEL, COMMAND, RESET, and RULES in Tekken Ball. Select takes CANCEL.
class PauseMenu {
public:
  static void installOverrides(Core &core);

private:
  static void drawOverride(Core *core);
};

} // namespace tekken3::ui
