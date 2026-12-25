// debug_menu.h — Tekken 3's debug menu: the fight warp (every game type that fights) through the menu's game start and
// character select.
#pragma once

#include "title_debug_menu.h"

namespace tekken3 {

class DebugMenu final : public psx::game::TitleDebugMenu {
public:
  DebugMenu();
};

} // namespace tekken3
