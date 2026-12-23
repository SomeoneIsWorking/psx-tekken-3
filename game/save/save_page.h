#pragma once

#include <cstdint>

class Core;

namespace tekken3::save {

// The option screen's card page (mode 5 page 3, overlay 05) as a PC game's: SAVE and LOAD act at once instead of asking
// for START, the AUTO SAVE row is gone because the game always saves by itself, and its words name saves, not a
// memory card. Applied at a frame boundary before the mode body, which then draws retail's own result line.
class SavePage {
public:
  void apply(Core &core);

private:
  static void reword(Core &core);

  bool reworded_ = false;
};

// The executable's own autosave message, once the boot has its image in place.
void rewordAutosaveError(Core &core);

} // namespace tekken3::save
