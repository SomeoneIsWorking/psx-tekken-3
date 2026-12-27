#pragma once

#include "escape_key.h"
#include "key_layout.h"
#include "touch_layout.h"

#include <cstdint>

class Core;

namespace tekken3 {

// The controls on keyboard, controller and touch screen. docs/controls.md gives the reasons.
psx::input::KeyLayout keyLayout();
psx::input::TouchLayout touchLayout();
// The touch buttons that do something now, one bit for each in touchLayout's order.
std::uint32_t touchButtonsShown(Core &core);
// What Esc does now (psx::game::GameRuntime::escapeStep), and whether Start ends what is on screen (skippable).
psx::input::EscapeStep escapeStep(Core &core);
bool skippable(Core &core);

// Before a frame's guest work: holds the game's own KEY CONFIG at retail's, so the limbs are the ones keyLayout names.
void keepRetailLimbs(Core &core);

} // namespace tekken3
