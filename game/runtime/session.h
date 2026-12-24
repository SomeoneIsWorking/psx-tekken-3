#pragma once

#include "game_runtime.h"
#include "guest_widescreen_projection.h"
#include "save/progress_save.h"
#include "ui/game_options.h"
#include "ui/options_menu.h"
#include "ui/prompt_icons.h"
#include "widescreen/margin_picture.h"

class Core;

namespace tekken3 {

// What one Core of Tekken 3 owns outside guest RAM, created with its Game.
class Session final : public psx::game::TitleSessionState {
public:
  explicit Session(Core &core) : promptIcons(core) {}

  // The plan the guest's last view-dimension call latched; the clippers and the tile wedge read it.
  psx::present::GuestProjectionPlan projectionPlan;
  widescreen::MarginPicture marginPicture;
  save::ProgressSave progressSave;
  ui::GameOptions gameOptions;
  ui::OptionsMenu optionsMenu;
  ui::PromptIcons promptIcons;
};

// The session of the Game `core` belongs to; aborts when it has none.
Session &session(Core &core);

} // namespace tekken3
