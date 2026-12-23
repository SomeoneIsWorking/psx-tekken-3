#include "widescreen/ball_gauges.h"

#include "core.h"
#include "frame/finite_frame.h"
#include "hud_anchor_packets.h"
#include "native_dispatch.h"
#include "runtime/session.h"

namespace tekken3::widescreen {
namespace {

constexpr std::uint32_t kDrawGauges = 0x800B49A8u;
constexpr std::uint32_t kDrawGaugesEntry = 0x27BDFF80u; // its first instruction, addiu sp, sp, -0x80
constexpr std::uint32_t kGameType = 0x800AFA88u;
constexpr std::uint32_t kBallGameType = 7u;
constexpr std::uint32_t kPacketPool = 0x800ADF64u;
constexpr std::uint32_t kDescriptorTableRoot = 0x10u;
constexpr int kScreenCentre = 184;

} // namespace

void BallGauges::follow(Core &core) {
  const bool resident = core.mem_r32(kGameType) == kBallGameType && core.mem_r32(kDrawGauges) == kDrawGaugesEntry;
  if (resident == installed_) {
    return;
  }
  if (resident) {
    psx::cpu::installNativeOverride(core, kDrawGauges, "Tekken3::ballGauges", drawOverride);
  } else {
    psx::cpu::removeNativeOverride(core, kDrawGauges);
  }
  installed_ = resident;
}

void BallGauges::drawOverride(Core *core) {
  const std::uint32_t link = core->r[31];
  const std::uint32_t first = core->mem_r32(kPacketPool);
  psx::cpu::callOriginalToReturn(
      *core, kDrawGauges, psx::cpu::ExecutionBudget::currentTurn(*core), "Tekken3::ballGauges original");
  core->r[31] = link;
  if (!session(*core).projectionPlan.widescreen()) {
    return;
  }
  const std::uint32_t root = core->mem_r32(core->mem_r32(frame::FiniteFrame::kCurrentBuffer) + kDescriptorTableRoot);
  const std::uint32_t end = core->mem_r32(kPacketPool);
  for (std::uint32_t packet = first; packet < end;) {
    const std::uint32_t next = packet + (core->mem_r8(packet + 3u) + 1u) * 4u;
    psx::present::anchorHudElement(*core, root, {.first = packet, .end = next}, kScreenCentre);
    packet = next;
  }
}

} // namespace tekken3::widescreen
