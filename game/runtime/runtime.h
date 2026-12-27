#pragma once

#include "debug/debug_menu.h"
#include "game_runtime.h"
#include "stock_pad_buffers.h"
#include "stock_vsync.h"
#include "widescreen/widescreen.h"

#include <memory>
#include <span>

class Core;
class Game;

namespace tekken3 {

// Tekken 3 (SLUS_004.02) on Record at its native 60 fps: the linked libetc VSync and libpad buffers bound at
// this executable's addresses, the finite frame driver, the widened projection and the debug menu.
class Runtime final : public psx::game::GameRuntime {
public:
  // The game draws 224 lines, 10 below the television's first.
  psx::present::VisibleLines visibleLines() const override {
    return {.top = 10, .count = 224};
  }
  Runtime();

  // Dispatches the retail entry until the frame driver's native main takes the loop.
  void startProgram(Core &core) override;
  void registerOverrides(Game &game) override;
  std::unique_ptr<psx::game::TitleSessionState> createSession(Game &game) override;
  std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game) override;
  void deliverPad(Core &core, const psx::input::PadDelivery &delivery) override;
  psx::input::KeyLayout keyLayout() const override;
  psx::input::TouchLayout touchLayout() const override;
  std::uint32_t touchButtonsShown(Core &core) const override;
  psx::input::EscapeStep escapeStep(Core &core) const override;
  bool skippable(Core &core) const override;
  std::uint32_t padPorts() const override {
    return psx::input::kPadPorts;
  }
  bool keyboardPlaysAlone() const override;
  std::span<const psx::present::OutlineFont> outlineFonts(Core &core) const override;
  const psx::present::OutlineGlyphs *outlineGlyphs(Core &core) const override;
  const psx::ui::MenuSkin *menuSkin() const override;
  std::span<const psx::game::TitleIntSetting> titleIntSettings() const override;
  bool offersTitleSettingValue(Core &core, const psx::game::TitleIntSetting &setting, long value) const override;

  bool quickSaves() const override {
    return true;
  }
  bool quickSaveReady(Core &core) const override;
  const psx::present::GuestWidescreenProjection *guestWidescreenProjection() const override;

  const psx::game::TitleDebugMenu &debugMenu() const override {
    return debugMenu_;
  }

private:
  psx::hle::StockVSync vsync_;
  psx::input::StockPadBuffers pad_;
  widescreen::WidescreenProjection projection_;
  DebugMenu debugMenu_;
};

} // namespace tekken3
