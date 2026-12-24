#pragma once

#include "key_layout.h"
#include "touch_layout.h"

class Core;

namespace tekken3 {

// The controls on keyboard, controller and touch screen. docs/controls.md gives the reasons.
psx::input::KeyLayout keyLayout();
psx::input::TouchLayout touchLayout();

// Before a frame's guest work: holds the game's own KEY CONFIG at retail's, so the limbs are the ones keyLayout names.
void keepRetailLimbs(Core &core);

} // namespace tekken3
