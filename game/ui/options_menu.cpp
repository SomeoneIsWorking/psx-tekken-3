#include "ui/options_menu.h"

#include "config_var.h"
#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <array>
#include <string>

namespace tekken3::ui {
namespace {

constexpr std::uint32_t kMode = 0x800AE204u;
constexpr std::uint32_t kPhase = 0x800AE224u;
constexpr std::uint16_t kMenuMode = 4u;
constexpr std::uint16_t kMenuChoosing = 1u;
constexpr std::uint16_t kOptionMode = 5u;
constexpr std::uint16_t kOptionShown = 1u;
constexpr std::uint16_t kOptionLeave = 2u; // back to the title menu

constexpr std::uint32_t kModeTransition = 0x8004F8F8u; // (mode)

// The title menu: taking a row holds the row strip and flashes it; the attract loop starts after 481 idle fields.
constexpr std::uint32_t kMenuHeld = 0x800EBFB8u;
constexpr std::uint32_t kMenuFlash = kMenuHeld + 0xCu;
constexpr std::uint32_t kMenuIdle = 0x800AE214u;
constexpr std::uint32_t kIdleAfterMove = 8u;

// Overlay 05's open page.
constexpr std::uint32_t kPage = 0x800EC020u;
constexpr std::uint8_t kListPage = 0u;
constexpr std::uint8_t kRecordsPage = 2u;

constexpr const char *kRecordsId = "records";
psx::config::Var<long> cvRecords("PSXPORT_TEKKEN3_RECORDS", 0, psx::config::kRunOnly);
const psx::config::Registration kRegistration{cvRecords};
constexpr std::array<const char *, 2> kNoValue{"", ""};

} // namespace

psx::game::TitleIntSetting recordsRow() {
  return {.id = kRecordsId,
          .label = "Records",
          .unit = "",
          .var = &cvRecords,
          .range = {.min = 0, .max = 1, .step = 1},
          .labels = kNoValue};
}

bool OptionsMenu::offersRecords(Core &core) {
  return core.mem_r16(kMode) == kMenuMode && core.mem_r16(kPhase) == kMenuChoosing;
}

void OptionsMenu::modeTransition(Core *core) {
  if (core->r[psx::cpu::kA0] != kOptionMode || core->mem_r16(kMode) != kMenuMode ||
      session(*core).optionsMenu.records_ != Records::Idle) {
    psx::cpu::callOriginalToReturn(
        *core, kModeTransition, psx::cpu::ExecutionBudget::currentTurn(*core), "Tekken3 mode transition");
    return;
  }
  core->mem_w16(kPhase, kMenuChoosing);
  core->mem_w32(kMenuHeld, 0u);
  core->mem_w32(kMenuFlash, 0u);
  core->game->rml_overlay.setVisible(true);
  lucent::info("tekken3-options", "OPTION MODE opens the port's menu");
}

void OptionsMenu::showRecords(Core &core) {
  const std::uint16_t mode = core.mem_r16(kMode);
  const std::uint16_t phase = core.mem_r16(kPhase);
  switch (records_) {
  case Records::Idle:
    return;
  case Records::Loading:
    if (mode == kOptionMode && phase == kOptionShown) {
      core.mem_w8(kPage, kRecordsPage);
      records_ = Records::Shown;
    }
    return;
  case Records::Shown:
    if (core.mem_r8(kPage) == kListPage) {
      core.mem_w16(kPhase, kOptionLeave);
      records_ = Records::Leaving;
    }
    return;
  case Records::Leaving:
    if (offersRecords(core)) {
      core.game->rml_overlay.revealMenuRow(std::string("title:") + kRecordsId);
      records_ = Records::Idle;
    }
    return;
  }
}

void OptionsMenu::apply(Core &core) {
  if (cvRecords.get() != 0) {
    cvRecords.set(0, psx::config::Layer::Value);
    if (offersRecords(core) && records_ == Records::Idle) {
      core.game->rml_overlay.setVisible(false);
      records_ = Records::Loading;
      const R3000 resume = core;
      psx::cpu::callGuestNow(core, "tekken3 records", kModeTransition, std::uint32_t{kOptionMode});
      static_cast<R3000 &>(core) = resume;
      lucent::info("tekken3-options", "the menu makes way for the records");
    }
  }
  showRecords(core);
  if (core.game->rml_overlay.visible() && offersRecords(core)) {
    core.mem_w32(kMenuIdle, kIdleAfterMove);
  }
}

void OptionsMenu::installOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kModeTransition, "Tekken3::OptionsMenu::modeTransition", modeTransition);
}

} // namespace tekken3::ui
