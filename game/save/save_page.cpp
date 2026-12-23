#include "save/save_page.h"

#include "core.h"
#include "guest_call.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <array>
#include <string_view>

namespace tekken3::save {
namespace {

constexpr std::uint32_t kMode = 0x800AE204u;
constexpr std::uint32_t kPhase = 0x800AE224u;
constexpr std::uint16_t kOptionMode = 5u;
constexpr std::uint32_t kPlaySound = 0x800753BCu; // (0, sound, 0)
constexpr std::uint32_t kDoneSound = 0x4D87u;

// Overlay 05: the open page, the card page's menu record (+4 its open row, +40 its row count) and its rows.
constexpr std::uint32_t kPage = 0x800EC020u;
constexpr std::uint8_t kCardPage = 3u;
constexpr std::uint32_t kCardMenu = 0x800EAD24u + kCardPage * 52u;
constexpr std::uint32_t kOpenRow = kCardMenu + 4u;
constexpr std::uint32_t kSaveRow = 1u;
constexpr std::uint32_t kLoadRow = 2u;
constexpr std::uint32_t kRowCount = kCardMenu + 40u;
constexpr std::uint32_t kRowBytes = 20u;
constexpr std::uint32_t kAutosaveRowEntry = 0x800B9214u;
constexpr std::uint32_t kExitRowEntry = kAutosaveRowEntry + kRowBytes;
// The row's phase: 0 asks, a result plus one shows its line until a button.
constexpr std::uint32_t kRowPhase = 0x800EC074u;

struct Rewording {
  std::uint32_t address = 0;
  std::string_view retail;
  std::string_view words; // no longer than `retail`
};

constexpr std::array kPageWords{
    Rewording{0x800B9048u, "MEMORY CARD", "SAVED GAME"},
    Rewording{0x800B9254u, "CARD SAVE", "SAVE"},
    Rewording{0x800B9248u, "CARD LOAD", "LOAD"},
    Rewording{0x800B93C8u, "SAVE OK!", "SAVED!"},
    Rewording{0x800B93D4u, "SAVE ERROR!", "SAVE FAILED"},
    Rewording{0x800B9338u, "CARD IS FULL!", "NO ROOM LEFT!"},
    Rewording{0x800B9310u, "LOAD OK!", "LOADED!"},
    Rewording{0x800B931Cu, "LOAD ERROR!", "LOAD FAILED"},
    Rewording{0x800B9348u, "NO TEKKEN 3 FILE!", "NO SAVED GAME!"},
};

constexpr Rewording kAutosaveError{0x800219DCu, "%c%f%H%VAUTO SAVE ERROR!", "%c%f%H%VCOULD NOT SAVE!"};

bool holds(Core &core, std::uint32_t address, std::string_view text) {
  for (const char letter : text) {
    if (core.mem_r8(address++) != static_cast<std::uint8_t>(letter)) {
      return false;
    }
  }
  return core.mem_r8(address) == 0u;
}

void replace(Core &core, const Rewording &text) {
  if (!holds(core, text.address, text.retail)) {
    lucent::error("tekken3-save", "0x{:08X} does not hold '{}'; left as it is", text.address, text.retail);
    return;
  }
  std::uint32_t at = text.address;
  for (const char letter : text.words) {
    core.mem_w8(at++, static_cast<std::uint8_t>(letter));
  }
  core.mem_w8(at, 0u);
}

} // namespace

void SavePage::reword(Core &core) {
  for (const Rewording &text : kPageWords) {
    replace(core, text);
  }
  for (std::uint32_t i = 0; i < kRowBytes; i += 4u) {
    core.mem_w32(kAutosaveRowEntry + i, core.mem_r32(kExitRowEntry + i));
  }
  core.mem_w32(kRowCount, 3u);
}

void SavePage::apply(Core &core) {
  if (core.mem_r16(kMode) != kOptionMode) {
    reworded_ = false;
    return;
  }
  // The loader (mode 2) has read the overlay anew.
  if (!reworded_ && holds(core, kPageWords[0].address, kPageWords[0].retail)) {
    reword(core);
  }
  reworded_ = true;
  if (core.mem_r16(kPhase) != 1u || core.mem_r8(kPage) != kCardPage || core.mem_r8(kRowPhase) != 0u) {
    return;
  }
  const std::uint32_t row = core.mem_r32(kOpenRow);
  if (row != kSaveRow && row != kLoadRow) {
    return;
  }
  ProgressSave &progress = session(core).progressSave;
  const ProgressSave::Result result = row == kSaveRow ? progress.write(core, false) : progress.load(core);
  core.mem_w8(kRowPhase, static_cast<std::uint8_t>(static_cast<unsigned>(result) + 1u));
  psx::cpu::callGuestNow(core, "tekken3 save page sound", kPlaySound, 0u, kDoneSound, 0u);
}

void rewordAutosaveError(Core &core) {
  replace(core, kAutosaveError);
}

} // namespace tekken3::save
