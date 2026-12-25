#include "render/main_table.h"

#include "core.h"
#include "frame/finite_frame.h"
#include "native_dispatch.h"

#include <cstdint>

namespace tekken3::render {
namespace {

using frame::FiniteFrame;

constexpr std::uint32_t kClear = 0x800817F8u;
constexpr std::uint32_t kFinish = 0x80029A28u;
constexpr std::uint32_t kGameType = 0x800AFA88u;
constexpr std::uint32_t kFirstOverlayStage = 7u; // Tekken Ball and Tekken Force keep the table's own order
constexpr std::uint32_t kOverlayStages = 2u;
constexpr std::uint32_t kLinkMask = 0x00FFFFFFu;

// The entries whose links trade places, from the table's first one: buckets 511 to 1 come before 872 to 512.
constexpr std::uint32_t kRootOffset = 0xFFCu;
constexpr std::uint32_t kUpper = 0xDA4u;
constexpr std::uint32_t kMiddle = 0x800u;
constexpr std::uint32_t kLower = 0x4u;

void relink(Core &core, std::uint32_t entry, std::uint32_t link) {
  core.mem_w32(entry, (core.mem_r32(entry) & ~kLinkMask) | (link & kLinkMask));
}

} // namespace

void MainTable::installOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kClear, "Tekken3::clearMainTable", clearOverride);
  psx::cpu::installNativeOverride(core, kFinish, "Tekken3::finishMainTable", finishOverride);
}

// FUN_800817F8(x, y, descriptor) empties the descriptor's table, so the host packets put into it are gone too.
void MainTable::clearOverride(Core *core) {
  const std::uint32_t descriptor = core->r[6];
  psx::cpu::callOriginalToReturn(
      *core, kClear, psx::cpu::ExecutionBudget::currentTurn(*core), "Tekken3::clearMainTable original");
  core->hostPackets.discard(core->mem_r32(descriptor + FiniteFrame::kDescriptorTableRoot));
}

// FUN_80029A28 without its second half, which links the chain past its empty entries to save the console's DMA time:
// a host packet names the entry it is drawn before, and an entry off the chain draws nothing.
void MainTable::finishOverride(Core *core) {
  if (core->mem_r32(kGameType) - kFirstOverlayStage < kOverlayStages) {
    return;
  }
  const std::uint32_t descriptor = core->mem_r32(FiniteFrame::kCurrentBuffer);
  const std::uint32_t table = core->mem_r32(descriptor + FiniteFrame::kDescriptorTableRoot) - kRootOffset;
  const std::uint32_t upper = core->mem_r32(table + kUpper);
  const std::uint32_t middle = core->mem_r32(table + kMiddle);
  const std::uint32_t lower = core->mem_r32(table + kLower);
  relink(*core, table + kUpper, middle);
  relink(*core, table + kLower, upper);
  relink(*core, table + kMiddle, lower);
}

} // namespace tekken3::render
