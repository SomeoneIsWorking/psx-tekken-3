#pragma once

#include <cstdint>
#include <vector>

class Core;

namespace tekken3::save {

// Tekken 3 keeps one save file: the options, records and unlocks in guest RAM, which the first loader card reads back
// at boot. It is written here without the player's asking whenever the loader (mode 2) or the ranking screen runs
// FUN_8004C3B8 and something changed, and when the player asks on the option screen (save_page.h).
class ProgressSave {
public:
  // What the option screen's pages store plus one as their phase (0x800DCF28, 0x800DCB7C).
  enum class Result : std::uint8_t { Done = 0, Failed = 1, NoRoom = 4, NoFile = 5 };

  // Retail's file through retail's builder and writer FUN_8004BEC0, created when there is none.
  Result write(Core &core, bool automatic);
  // Retail's read FUN_8004C240 of the file into guest RAM.
  Result load(Core &core);

  static void installOverrides(Core &core);

private:
  static void autosaveOverride(Core *core);
  void autosave(Core &core);

  // The saved RAM but its play time, as the file last held it or as the boot's load left it.
  std::vector<std::uint8_t> kept_;
};

} // namespace tekken3::save
