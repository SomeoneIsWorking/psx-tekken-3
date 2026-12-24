#pragma once

#include "outline_text.h"

#include <cstdint>
#include <optional>
#include <span>

class Core;

namespace tekken3::ui {

// The game's pictures of PlayStation buttons, drawn as the key or button the player has set: the four of the RECORDS
// page, and the clusters of four discs that name the limbs in the command list. A cluster becomes one picture a limb.
// Under a PlayStation controller all of them stay.
class PromptIcons final : public psx::present::OutlineGlyphs {
public:
  explicit PromptIcons(Core &core) : core_(core) {}

  static std::span<const psx::present::OutlineFont> fonts();
  [[nodiscard]] std::optional<std::uint8_t> glyphFont(std::uint32_t packet) const override;

  static void installOverrides(Core &core);

private:
  static void commandListText(Core *core);

  Core &core_;
};

// The texts that write START and SELECT in letters name the key or button that is set.
void namePromptWords(Core &core);

} // namespace tekken3::ui
