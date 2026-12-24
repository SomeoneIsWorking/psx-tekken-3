#pragma once

#include "title_settings.h"

#include <cstdint>

class Core;

namespace tekken3::ui {

// OPTION MODE of the title menu opens the port's menu. The game's option screen (mode 5, overlay 05) is loaded only to
// show its RECORDS page, from a row of that menu.
class OptionsMenu {
public:
  // At a field boundary, before the mode body.
  void apply(Core &core);

  // The title menu waits for a choice, so the records can be shown.
  static bool offersRecords(Core &core);
  // The records page has been asked for and is not left yet.
  [[nodiscard]] bool showsRecords() const {
    return records_ != Records::Idle;
  }

  static void installOverrides(Core &core);

private:
  enum class Records : std::uint8_t { Idle, Loading, Shown, Leaving };

  static void modeTransition(Core *core);
  void showRecords(Core &core);

  Records records_ = Records::Idle;
};

// The menu's Records row, which holds nothing: choosing it shows the page.
psx::game::TitleIntSetting recordsRow();

} // namespace tekken3::ui
