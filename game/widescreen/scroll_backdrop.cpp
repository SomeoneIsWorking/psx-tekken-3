#include "widescreen/scroll_backdrop.h"

#include "core.h"
#include "frame/finite_frame.h"
#include "guest_call.h"
#include "host_packets.h"
#include "native_dispatch.h"
#include "ordering_table.h"
#include "runtime/session.h"
#include "widescreen/guest_arith.h"
#include "widescreen/widescreen.h"

#include <lucent/log.h>

#include <cstdint>
#include <cstdlib>
#include <vector>

namespace tekken3::widescreen {
namespace {

using frame::FiniteFrame;

constexpr std::uint32_t kStageDraw = 0x8006D7CCu;
constexpr std::uint32_t kCallbackRenderGuard = 0x800ADCA4u;
constexpr std::uint32_t kGameType = 0x800AFA88u;
constexpr std::uint32_t kSideScrollGameType = 8u;
constexpr std::uint32_t kActiveBufferIndex = 0x800ADEFCu;

// What FUN_800B4914 calls before its column loop: the zero-angle rotation, its composition with the view and the
// projection of the origin, whose screen y is the backdrop's horizon.
constexpr std::uint32_t kRotMatrix = 0x8003A490u;
constexpr std::uint32_t kComposeLocalMatrix = 0x8003785Cu;
constexpr std::uint32_t kRotTransPers = 0x80082758u;
constexpr std::uint32_t kView = 0x800ADF70u;
constexpr std::uint32_t kCameraX = 0x800A85D4u;
constexpr std::int32_t kViewDepth = 0x9C4;
constexpr std::uint32_t kSinTable = 0x8001E8C4u;
constexpr std::uint32_t kCosTable = 0x8001F0C4u;

// The overlay's backdrop state (resident while game type 8 runs).
constexpr std::uint32_t kMapColumns = 0x800B6B94u;
constexpr std::uint32_t kMapRows = 0x800B6B98u;
constexpr std::uint32_t kTileWords = 0x800B6B9Cu;
constexpr std::uint32_t kTileCluts = 0x800B6BA0u;
constexpr std::uint32_t kScrollDivisor = 0x800B6BA4u;
constexpr std::uint32_t kBucket = 0x800B6BA8u;
constexpr std::uint32_t kSlopeAngle = 0x800B6BACu;
constexpr std::uint32_t kStageKind = 0x800B6BB0u;
constexpr std::uint32_t kScroll = 0x800B6C0Cu;
constexpr std::uint32_t kEndShown = 0x800B6C10u;
constexpr std::uint32_t kMarkers = 0x800B6B34u;
constexpr std::uint32_t kMarkerBufferStride = 0x30u;
constexpr std::uint32_t kPrimitiveBlock = 0x800ADD58u;
constexpr std::uint32_t kSpriteBufferStride = 0x348u;

constexpr std::uint32_t kDescriptorOtBase = 0x4u;
constexpr std::uint32_t kDescriptorTableRoot = 0x10u;

constexpr std::int32_t kTile = 64;
constexpr std::int32_t kFixed = 12;
constexpr std::int32_t kRetailColumns = 7;
constexpr std::int32_t kTopLimit = -0x40000;
constexpr std::int32_t kBottomLimit = 0x1E0000;
constexpr std::uint32_t kMarkerKind = 3u;
constexpr std::uint32_t kDrawModeDither = 0xE1000200u;
constexpr std::uint32_t kSpriteWords = 4u;
constexpr std::uint32_t kMarkerWords = 3u;

// The frame FUN_800B4914 keeps below the caller's stack, and its buffers' places in it.
constexpr std::uint32_t kFrameBytes = 0xB0u;
constexpr std::uint32_t kAngles = 0x10u;
constexpr std::uint32_t kMatrix = 0x38u;
constexpr std::uint32_t kTranslation = 0x4Cu;
constexpr std::uint32_t kScreenXY = 0x58u;
constexpr std::uint32_t kDepth = 0x60u;
constexpr std::uint32_t kFlag = 0x64u;

std::int32_t floorMod(std::int32_t value, std::int32_t modulus) {
  const std::int32_t rest = value % modulus;
  return rest < 0 ? rest + modulus : rest;
}

// A 20.12 coordinate as the guest truncates it toward zero.
std::int32_t whole(std::int32_t fixed) {
  return (fixed < 0 ? fixed + 0xFFF : fixed) >> kFixed;
}

std::uint32_t screenWord(std::int32_t x, std::int32_t y) {
  return (static_cast<std::uint32_t>(y & 0xFFFF) << 16u) | static_cast<std::uint32_t>(x & 0xFFFF);
}

// A packet word count from its tag, checked against what the backdrop's packets are.
void requireWords(Core &core, std::uint32_t packet, std::uint32_t words, const char *what) {
  if ((core.mem_r32(packet) >> 24u) != words) {
    lucent::error("wide", "Tekken 3 backdrop {} at 0x{:08X} carries {} words, not {}", what, packet,
                  core.mem_r32(packet) >> 24u, words);
    std::abort();
  }
}

// The screen y of the backdrop's horizon: FUN_800B4914's own calls, on a frame below the caller's stack.
std::int32_t horizonY(Core &core, std::uint32_t entryRa) {
  const std::uint32_t callerSp = core.r[29];
  const std::uint32_t frame = callerSp - kFrameBytes;
  core.r[29] = frame;
  for (std::uint32_t half = 0; half < 3; ++half) {
    core.mem_w16(frame + kAngles + half * 2u, 0);
  }
  core.r[31] = entryRa;
  psx::cpu::callGuestNow(core, "Tekken3 backdrop rotation", kRotMatrix, frame + kAngles, frame + kMatrix);
  core.mem_w32(frame + kTranslation, core.mem_r32(kCameraX));
  core.mem_w32(frame + kTranslation + 4u, 0);
  core.mem_w32(frame + kTranslation + 8u, static_cast<std::uint32_t>(kViewDepth));
  core.r[31] = entryRa;
  psx::cpu::callGuestNow(core, "Tekken3 backdrop view", kComposeLocalMatrix, kView, frame + kMatrix);
  core.r[31] = entryRa;
  psx::cpu::callGuestNow(
      core, "Tekken3 backdrop horizon", kRotTransPers, frame + kAngles, frame + kScreenXY, frame + kDepth,
      frame + kFlag);
  const auto y = static_cast<std::int16_t>(core.mem_r16(frame + kScreenXY + 2u));
  core.r[29] = callerSp;
  core.r[31] = entryRa;
  return y;
}

} // namespace

void ScrollBackdrop::install(Core &core) const {
  psx::cpu::installNativeOverride(core, kStageDraw, "Tekken3::stageDraw", stageDrawOverride);
}

void ScrollBackdrop::stageDrawOverride(Core *core) {
  const std::uint32_t entryRa = core->r[31];
  const bool scrolling =
      core->mem_r32(kCallbackRenderGuard) == 0 && core->mem_r32(kGameType) == kSideScrollGameType;
  psx::cpu::callOriginalToReturn(
      *core, kStageDraw, psx::cpu::ExecutionBudget::currentTurn(*core), "Tekken3::stageDraw original");
  core->r[31] = entryRa;
  if (!scrolling) {
    return;
  }
  session(*core).marginPicture.stageDrawn();
  const psx::present::GuestProjectionPlan &plan = session(*core).projectionPlan;
  if (!plan.widescreen()) {
    return;
  }
  const CanvasColumns columns = canvasColumns(plan);
  submitMarginColumns(*core, columns.left, columns.right);
  core->r[31] = entryRa;
}

// FUN_800B4914's column loop over the columns whose 64 pixels meet the canvas outside retail's seven. Retail
// starts at x = 64 * (scroll / 64) - scroll and steps one tile right, lowering the row by the slope after every
// column whose map index becomes a multiple of three; a column left of the first rises by the same rule.
void ScrollBackdrop::submitMarginColumns(Core &core, int leftColumn, int rightColumn) {
  const std::uint32_t buffer = core.mem_r32(kActiveBufferIndex);
  const std::int32_t mapColumns = s32(core, kMapColumns);
  const std::int32_t rows = s32(core, kMapRows);
  const std::uint32_t primitives = core.mem_r32(kPrimitiveBlock);
  if (core.mem_r32(kEndShown) != 0 || rows <= 0 || primitives == 0) {
    return;
  }
  const std::int32_t divisor = s32(core, kScrollDivisor);
  const std::uint32_t angle = core.mem_r32(kSlopeAngle) & 0xFFFu;
  const auto sine = static_cast<std::int16_t>(core.mem_r16(kSinTable + angle * 2u));
  const auto cosine = static_cast<std::int16_t>(core.mem_r16(kCosTable + angle * 2u));
  if (divisor == 0 || mapColumns <= 0 || cosine == 0) {
    lucent::error("wide", "Tekken 3 backdrop divisor {}, map columns {}, cosine {}", divisor, mapColumns, cosine);
    std::abort();
  }
  const std::int32_t span = mapColumns * kTile;
  std::int32_t scroll = (s32(core, kScroll) / divisor) % span;
  if (scroll < 0) {
    scroll += span;
  }
  const std::int32_t firstColumn = scroll / kTile;
  const std::int32_t firstX = firstColumn * kTile - scroll;
  const std::int32_t slope = mul32(0xC0000 / cosine, sine);
  const std::int32_t phase = (scroll / 192) * 192 - scroll;
  const std::int32_t topY = static_cast<std::int32_t>(
      (static_cast<std::uint32_t>(horizonY(core, core.r[31]) - rows * kTile) << kFixed) +
      static_cast<std::uint32_t>(mul32((0xB8000 - phase * (1 << kFixed)) / cosine, sine)));

  const std::uint32_t sprites = primitives + buffer * kSpriteBufferStride;
  requireWords(core, sprites, kSpriteWords, "sprite");
  const std::uint32_t spriteCode = core.mem_r32(sprites + 4u);
  const std::uint32_t spriteSize = core.mem_r32(sprites + 16u);
  const std::uint32_t markers = kMarkers + buffer * kMarkerBufferStride;
  const bool marked = core.mem_r32(kStageKind) == kMarkerKind;
  if (marked) {
    requireWords(core, markers, kMarkerWords, "marker");
  }

  std::int32_t lowest = 0;
  while (firstX + (lowest - 1) * kTile + kTile > leftColumn) {
    --lowest;
  }
  std::int32_t highest = kRetailColumns - 1;
  while (firstX + (highest + 1) * kTile < rightColumn) {
    ++highest;
  }
  if (lowest == 0 && highest == kRetailColumns - 1) {
    return;
  }
  // The rise of column k over column 0: the slope once per index k' in (k, 0] that is a multiple of three, and the
  // fall the same way for k > 0.
  const auto rise = [&](std::int32_t column) {
    std::int32_t steps = 0;
    for (std::int32_t k = column + 1; k <= 0; ++k) {
      steps += floorMod(firstColumn + k, 3) == 0 ? 1 : 0;
    }
    for (std::int32_t k = 1; k <= column; ++k) {
      steps -= floorMod(firstColumn + k, 3) == 0 ? 1 : 0;
    }
    return mul32(steps, slope);
  };

  // Retail links each column after the last, so the walk meets the latest first: rows last to first, columns right
  // to left, a marker before its column's draw mode and sprite.
  std::vector<std::uint32_t> words;
  const std::uint32_t tileWords = core.mem_r32(kTileWords);
  const std::uint32_t tileCluts = core.mem_r32(kTileCluts);
  for (std::int32_t row = rows - 1; row >= 0; --row) {
    for (std::int32_t column = highest; column >= lowest; --column) {
      if (column >= 0 && column < kRetailColumns) {
        continue;
      }
      const std::int32_t x = firstX + column * kTile;
      const std::int32_t y = topY + row * (kTile << kFixed) + rise(column);
      const std::int32_t mapColumn = floorMod(firstColumn + column, mapColumns);
      if (marked && row == rows - 1 && mapColumn == 0) {
        words.push_back(core.mem_r32(markers + 4u));
        words.push_back(screenWord(x, whole(y) + kTile));
        words.push_back(core.mem_r32(markers + 12u));
      }
      if (y < kTopLimit || y > kBottomLimit) {
        continue;
      }
      const std::uint32_t tile = static_cast<std::uint32_t>(mapColumn + row * mapColumns) * 2u;
      const std::uint32_t texel = core.mem_r16(tileWords + tile);
      const std::uint32_t clut = core.mem_r16(tileCluts + tile);
      const std::uint32_t page = ((texel >> 8u) & 0x10u) | ((texel >> 8u) & 0xFu);
      words.push_back(kDrawModeDither | page);
      words.push_back(spriteCode);
      words.push_back(screenWord(x, whole(y)));
      words.push_back((clut << 16u) | (((texel << 4u) & 0xC0u) << 8u) | ((texel & 3u) << 6u));
      words.push_back(spriteSize);
    }
  }
  if (words.empty()) {
    return;
  }
  const std::uint32_t descriptor = core.mem_r32(FiniteFrame::kCurrentBuffer);
  const std::uint32_t root = core.mem_r32(descriptor + kDescriptorTableRoot);
  const std::uint32_t bucket = core.mem_r32(descriptor + kDescriptorOtBase) + core.mem_r32(kBucket) * 4u;
  const std::uint32_t node = psx::gpu::guestAddressOf(core.mem_r32(bucket) & psx::gpu::kOtNextAddressMask);
  core.hostPackets.discard(root);
  core.hostPackets.insertBefore(core, root, node, words);
}

} // namespace tekken3::widescreen
