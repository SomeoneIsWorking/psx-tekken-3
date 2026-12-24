#pragma once

#include "title_settings.h"

#include <span>

class Core;

namespace tekken3::ui {

// The game's own options, kept in the settings file and given to the game whatever its save holds.
std::span<const psx::game::TitleIntSetting> gameOptionSettings();

class GameOptions {
public:
  // At a field boundary.
  void follow(Core &core);

private:
  bool saveSeen_ = false;
};

} // namespace tekken3::ui
