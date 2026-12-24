#pragma once

#include <cstdint>
#include <vector>

class Core;

namespace tekken3::save {

// Tekken 3 keeps one save file: the options, records and unlocks in guest RAM, which the first loader card reads back
// at boot. It is written here without the player's asking whenever the loader (mode 2) or the ranking screen runs
// FUN_8004C3B8 and something changed.
class ProgressSave {
public:
  static void installOverrides(Core &core);

private:
  static void autosaveOverride(Core *core);
  void autosave(Core &core);
  // Retail's file through retail's builder and writer FUN_8004BEC0, created when there is none; false when it failed.
  bool write(Core &core);

  // The saved RAM but its play time, as the file last held it or as the boot's load left it.
  std::vector<std::uint8_t> kept_;
};

// The executable's own autosave message in words about the save, once the boot has its image in place.
void rewordAutosaveError(Core &core);

} // namespace tekken3::save
