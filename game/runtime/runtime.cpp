#include "runtime/runtime.h"

#include "cd/sector_ready_order.h"
#include "core.h"
#include "fieldclock/field_clock.h"
#include "frame/frame_driver.h"
#include "game.h"
#include "movie/title_movie.h"
#include "render/fighter_joints.h"
#include "render/gpu_queue_timeout.h"
#include "render/main_table.h"
#include "runtime/controls.h"
#include "runtime/session.h"
#include "save/progress_save.h"
#include "tekken3_menu_skin.h"
#include "ui/game_options.h"
#include "ui/options_menu.h"
#include "ui/pause_menu.h"
#include "ui/prompt_icons.h"

#include <string_view>

namespace tekken3 {
namespace {

// FUN_800B0B9C passes each 42-byte pad record's +2 receive buffer to InitPAD (FUN_800946A8).
constexpr psx::input::StockPadBuffers::Layout kPadBuffers{
    .slot0Buffer = 0x800A9132u,
    .slot1Buffer = 0x800A915Cu,
};

} // namespace

// Every VSync outside the overridden display init passes a negative mode, a field-count query.
Runtime::Runtime() : vsync_({.entry = field::kEntry, .queryCounter = field::kCounter}), pad_(kPadBuffers) {}

void Runtime::startProgram(Core &core) {
  core.game->frameDriverAs<frame::FrameDriver>().runBootPrefix(core);
}

void Runtime::registerOverrides(Game &game) {
  vsync_.bind(game);
  game.frameDriverAs<frame::FrameDriver>().installOverrides();
  cd::installOverrides(game.core);
  movie::installOverrides(game.core);
  render::installOverrides(game.core);
  render::FighterJoints::installOverrides(game.core);
  render::MainTable::installOverrides(game.core);
  save::ProgressSave::installOverrides(game.core);
  ui::OptionsMenu::installOverrides(game.core);
  ui::PauseMenu::installOverrides(game.core);
  ui::PromptIcons::installOverrides(game.core);
  projection_.install(game.core);
}

std::unique_ptr<psx::game::TitleSessionState> Runtime::createSession(Game &game) {
  return std::make_unique<Session>(game.core);
}

std::unique_ptr<psx::game::FrameDriver> Runtime::createFrameDriver(Game &game) {
  return std::make_unique<frame::FrameDriver>(game);
}

bool Runtime::quickSaveReady(Core &core) const {
  return core.game->frameDriverAs<frame::FrameDriver>().atRest() && !session(core).optionsMenu.showsRecords();
}

void Runtime::deliverPad(Core &core, const psx::input::PadDelivery &delivery) {
  pad_.deliver(core, delivery);
}

psx::input::KeyLayout Runtime::keyLayout() const {
  return tekken3::keyLayout();
}

psx::input::TouchLayout Runtime::touchLayout() const {
  return tekken3::touchLayout();
}

std::uint32_t Runtime::touchButtonsShown(Core &core) const {
  return tekken3::touchButtonsShown(core);
}

psx::input::EscapeStep Runtime::escapeStep(Core &core) const {
  return tekken3::escapeStep(core);
}

bool Runtime::skippable(Core &core) const {
  return tekken3::skippable(core);
}

std::span<const psx::present::OutlineFont> Runtime::outlineFonts(Core &) const {
  return ui::PromptIcons::fonts();
}

const psx::present::OutlineGlyphs *Runtime::outlineGlyphs(Core &core) const {
  return &session(core).promptIcons;
}

const psx::ui::MenuSkin *Runtime::menuSkin() const {
  return &tekken3_menu::skin;
}

std::span<const psx::game::TitleIntSetting> Runtime::titleIntSettings() const {
  return ui::gameOptionSettings();
}

bool Runtime::offersTitleSettingValue(Core &core, const psx::game::TitleIntSetting &setting, long value) const {
  return value == setting.range.min || std::string_view(setting.id) != ui::recordsRow().id ||
         ui::OptionsMenu::offersRecords(core);
}

bool Runtime::keyboardPlaysAlone() const {
  return ui::keyboardPlaysAlone();
}

const psx::present::GuestWidescreenProjection *Runtime::guestWidescreenProjection() const {
  return &projection_;
}

} // namespace tekken3
