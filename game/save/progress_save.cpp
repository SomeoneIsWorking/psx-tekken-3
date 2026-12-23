#include "save/progress_save.h"

#include "core.h"
#include "game.h"
#include "guest_call.h"
#include "memcard.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <algorithm>

namespace tekken3::save {
namespace {

constexpr const char *kFileName = "BASLUS-00402TEKKEN-3";
constexpr std::uint32_t kDevicePath = 0x800219CCu; // "bu00:"
constexpr std::uint32_t kDevicePathBytes = 5u;

// (path, header, header bytes, data, data bytes, mode) -> Result; mode 1 creates a missing file.
constexpr std::uint32_t kBuildAndWrite = 0x8004BEC0u;
constexpr std::uint32_t kReadAndCheck = 0x8004C240u;
constexpr std::uint32_t kWriteCreating = 1u;
constexpr std::uint32_t kHalfBytes = 0x200u;
constexpr std::uint32_t kFileBytes = 2u * kHalfBytes;

// The two saved areas FUN_8004BEC0 copies.
constexpr std::uint32_t kOptions = 0x80097EF0u;
constexpr std::uint32_t kOptionsBytes = 0x48u;
// The fields played, counted on every screen: saved, but no reason to save.
constexpr std::uint32_t kPlayTime = 0x80097F00u;
constexpr std::uint32_t kPlayTimeBytes = 4u;
constexpr std::uint32_t kRecords = 0x80097F4Cu;
constexpr std::uint32_t kRecordsBytes = 0x1B0u;

constexpr std::uint32_t kAutosave = 0x8004C3B8u;
constexpr std::uint32_t kBootLoadDone = 0x80097F3Du; // mode 2 phase 7 sets it after its FUN_8004C370
constexpr std::uint32_t kChanged = 0x800ADF60u;      // FUN_8004C390, after a fight's records or an unlock
constexpr std::uint32_t kErrorFields = 0x800ADF61u;  // FUN_8004C470 shows its message this long
constexpr std::uint8_t kErrorShown = 0x78u;

// What the file holds of guest RAM, the play time as zero.
std::vector<std::uint8_t> savedAreas(Core &core) {
  std::vector<std::uint8_t> bytes;
  bytes.reserve(kOptionsBytes + kRecordsBytes);
  for (std::uint32_t i = 0; i < kOptionsBytes; ++i) {
    bytes.push_back(static_cast<std::uint8_t>(core.mem_r8(kOptions + i)));
  }
  for (std::uint32_t i = 0; i < kRecordsBytes; ++i) {
    bytes.push_back(static_cast<std::uint8_t>(core.mem_r8(kRecords + i)));
  }
  std::fill_n(bytes.begin() + (kPlayTime - kOptions), kPlayTimeBytes, std::uint8_t{0});
  return bytes;
}

} // namespace

ProgressSave::Result ProgressSave::write(Core &core, bool automatic) {
  if (!core.game->memcard.present()) {
    lucent::error("tekken3-save", "the save file cannot be opened; nothing was saved");
    return Result::Failed;
  }
  // The caller's frame FUN_8004C138 has: the path, the two halves of the file, and the arguments' save area.
  const std::uint32_t stack = core.r[29];
  const std::uint32_t data = stack - kHalfBytes;
  const std::uint32_t header = data - kHalfBytes;
  const std::uint32_t path = header - 0x28u;
  core.r[29] = path - 0x18u;
  for (std::uint32_t i = 0; i < kDevicePathBytes; ++i) {
    core.mem_w8(path + i, core.mem_r8(kDevicePath + i));
  }
  std::uint32_t at = path + kDevicePathBytes;
  for (const char *letter = kFileName; *letter != '\0'; ++letter) {
    core.mem_w8(at++, static_cast<std::uint8_t>(*letter));
  }
  core.mem_w8(at, 0u);
  core.mem_w32(core.r[29] + 0x10u, kHalfBytes);
  core.mem_w32(core.r[29] + 0x14u, kWriteCreating);
  const auto result = static_cast<Result>(
      psx::cpu::callGuestNowResult(core, "tekken3 save", kBuildAndWrite, path, header, kHalfBytes, data));
  core.r[29] = stack;
  if (result != Result::Done) {
    lucent::error("tekken3-save", "FUN_8004BEC0 answered {}; nothing was saved", static_cast<unsigned>(result));
    return result;
  }
  kept_ = savedAreas(core);
  core.game->cardAutosave.kept(kFileName, kFileBytes, automatic);
  lucent::info("tekken3-save", "progress saved{}", automatic ? " by itself" : "");
  return Result::Done;
}

ProgressSave::Result ProgressSave::load(Core &core) {
  // Without the file the retail read asks the card for its state and waits on its events.
  if (core.game->memcard.dirFind(kFileName) < 0) {
    return Result::NoFile;
  }
  const auto result = static_cast<Result>(psx::cpu::callGuestNowResult(core, "tekken3 load", kReadAndCheck));
  if (result == Result::Done) {
    kept_ = savedAreas(core);
    core.mem_w8(kChanged, 0u);
  }
  return result;
}

// Retail saves here only with AUTO SAVE turned on, into a file that already exists, and never for a changed option.
void ProgressSave::autosave(Core &core) {
  const bool changed = core.mem_r8(kChanged) != 0u;
  core.mem_w8(kChanged, 0u);
  // Before the boot's load the RAM holds defaults, which must not replace the player's file.
  if (core.mem_r8(kBootLoadDone) == 0u) {
    return;
  }
  std::vector<std::uint8_t> now = savedAreas(core);
  if (kept_.empty()) {
    kept_ = now;
  }
  if (changed || now != kept_) {
    core.mem_w8(kErrorFields, write(core, true) == Result::Done ? 0u : kErrorShown);
  }
}

void ProgressSave::autosaveOverride(Core *core) {
  const std::uint32_t link = core->r[31];
  session(*core).progressSave.autosave(*core);
  core->r[31] = link;
}

void ProgressSave::installOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kAutosave, "Tekken3::autosave", autosaveOverride);
}

} // namespace tekken3::save
