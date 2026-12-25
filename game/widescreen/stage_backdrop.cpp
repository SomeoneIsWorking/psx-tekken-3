#include "widescreen/stage_backdrop.h"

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
constexpr std::uint32_t kBallGameType = 7u;
constexpr std::uint32_t kActiveBufferIndex = 0x800ADEFCu;

// What both backdrops call before their column loops: the zero-angle rotation, its composition with the view at a
// translation and the projection of the origin, whose screen y is the backdrop's horizon.
constexpr std::uint32_t kRotMatrix = 0x8003A490u;
constexpr std::uint32_t kComposeLocalMatrix = 0x8003785Cu;
constexpr std::uint32_t kRotTransPers = 0x80082758u;
constexpr std::uint32_t kView = 0x800ADF70u;
constexpr std::uint32_t kCameraX = 0x800A85D4u;
constexpr std::uint32_t kCameraY = 0x800A85D8u;
constexpr std::uint32_t kCameraZ = 0x800A85DCu;
constexpr std::uint32_t kCameraYaw = 0x800A85C4u;
constexpr std::uint32_t kApplyMatrix = 0x80081E78u;
constexpr std::int32_t kViewDepth = 0x9C4;

// The side-scrolling overlay's backdrop state (resident while game type 8 runs).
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

constexpr std::int32_t kTile = 64;
constexpr std::int32_t kFixed = 12;
constexpr std::int32_t kRetailColumns = 7;
constexpr std::int32_t kTopLimit = -0x40000;
constexpr std::int32_t kBottomLimit = 0x1E0000;
constexpr std::uint32_t kMarkerKind = 3u;
constexpr std::uint32_t kDrawModeDither = 0xE1000200u;
constexpr std::uint32_t kSpriteWords = 4u;
constexpr std::uint32_t kMarkerWords = 3u;
constexpr std::uint32_t kSkyWords = 3u;

// Tekken Ball's overlay (resident while game type 7 runs): FUN_800B5A48 draws nothing while 0x800AFAC0 is 1, and
// StageDraw calls it only while 0x800AFAA0 is clear. That byte holds a bit per player who is True Ogre: his stage is
// the ground on a black tile over the whole buffer (FUN_80048374), with no clipped primitive.
constexpr std::uint32_t kDarkStage = 0x800AFAA0u;
constexpr std::uint32_t kBallState = 0x800AFAC0u;
constexpr std::uint32_t kBallHidden = 1u;
constexpr std::uint32_t kBallMapColumns = 0x800B6660u;
constexpr std::uint32_t kBallMapRows = 0x800B6664u;
constexpr std::uint32_t kBallTileWords = 0x800B6668u;
constexpr std::uint32_t kBallTileCluts = 0x800B666Cu;
constexpr std::uint32_t kBallScrollDivisor = 0x800B6670u;
constexpr std::uint32_t kBallYawAtState = 0x800B6674u;
// Selects the map column offset FUN_800B5A48 adds: 16 when it is 2 and kBallState is nonzero, 10 above 2, else 2.
constexpr std::uint32_t kColumnSelect = 0x80096F2Cu;
// Per buffer, 0x10 apart: the sky TILE (+4 colour, +8 xy, +12 wh) linked into bucket 0x3FE after the sprites.
constexpr std::uint32_t kBallSky = 0x800B6640u;
constexpr std::uint32_t kBallSkyStride = 0x10u;
constexpr std::uint32_t kBallSkyBucket = 0x3FEu;
constexpr std::uint32_t kBallSpriteBucket = 0x3F0u;
// The primitive block's sprites, 0x960 bytes per buffer.
constexpr std::uint32_t kBallSpriteBufferStride = 0x960u;
constexpr std::int32_t kBallTile = 32;
constexpr std::int32_t kBallRetailColumns = 15;
constexpr std::int32_t kBallDepthOffset = 0x1A00;
constexpr std::int32_t kBallHeight = 0x100;
constexpr std::int32_t kBallTopLimit = -0x20000;

// The frame the backdrops keep below the caller's stack, and its buffers' places in it.
constexpr std::uint32_t kFrameBytes = 0xB0u;
constexpr std::uint32_t kAngles = 0x10u;
constexpr std::uint32_t kMatrix = 0x38u;
constexpr std::uint32_t kTranslation = 0x4Cu;
constexpr std::uint32_t kScreenXY = 0x58u;
constexpr std::uint32_t kDepth = 0x60u;
constexpr std::uint32_t kFlag = 0x64u;
constexpr std::uint32_t kCameraVector = 0x68u;
constexpr std::uint32_t kViewVector = 0x78u;

std::int32_t floorMod(std::int32_t value, std::int32_t modulus) {
  const std::int32_t rest = value % modulus;
  return rest < 0 ? rest + modulus : rest;
}

struct MapColumn {
  std::int32_t column = 0;
  bool mirrored = false;
};

// The map column drawn `column` columns right of retail's first. The panorama's two ends do not join, and retail
// starts past them, so a margin past an end shows the picture mirrored there.
MapColumn panoramaColumn(std::int32_t firstMapColumn, std::int32_t column, std::int32_t mapColumns) {
  const std::int32_t at = firstMapColumn + column;
  const std::int32_t lastMapColumn = firstMapColumn + kBallRetailColumns - 1;
  const std::int32_t start = firstMapColumn - floorMod(firstMapColumn, mapColumns);
  const std::int32_t end = lastMapColumn - floorMod(lastMapColumn, mapColumns) + mapColumns;
  if (at < start) {
    return {floorMod(2 * start - 1 - at, mapColumns), true};
  }
  if (at >= end) {
    return {floorMod(2 * end - 1 - at, mapColumns), true};
  }
  return {floorMod(at, mapColumns), false};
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
    lucent::error("wide",
                  "Tekken 3 backdrop {} at 0x{:08X} carries {} words, not {}",
                  what,
                  packet,
                  core.mem_r32(packet) >> 24u,
                  words);
    std::abort();
  }
}

// The screen y of a backdrop's horizon: the overlay's own calls, on a frame below the caller's stack.
std::int32_t horizonY(Core &core, std::uint32_t entryRa, std::int32_t tx, std::int32_t ty, std::int32_t tz) {
  const std::uint32_t callerSp = core.r[29];
  const std::uint32_t frame = callerSp - kFrameBytes;
  core.r[29] = frame;
  for (std::uint32_t half = 0; half < 3; ++half) {
    core.mem_w16(frame + kAngles + half * 2u, 0);
  }
  core.r[31] = entryRa;
  psx::cpu::callGuestNow(core, "Tekken3 backdrop rotation", kRotMatrix, frame + kAngles, frame + kMatrix);
  core.mem_w32(frame + kTranslation, static_cast<std::uint32_t>(tx));
  core.mem_w32(frame + kTranslation + 4u, static_cast<std::uint32_t>(ty));
  core.mem_w32(frame + kTranslation + 8u, static_cast<std::uint32_t>(tz));
  core.r[31] = entryRa;
  psx::cpu::callGuestNow(core, "Tekken3 backdrop view", kComposeLocalMatrix, kView, frame + kMatrix);
  core.r[31] = entryRa;
  psx::cpu::callGuestNow(core,
                         "Tekken3 backdrop horizon",
                         kRotTransPers,
                         frame + kAngles,
                         frame + kScreenXY,
                         frame + kDepth,
                         frame + kFlag);
  const auto y = static_cast<std::int16_t>(core.mem_r16(frame + kScreenXY + 2u));
  core.r[29] = callerSp;
  core.r[31] = entryRa;
  return y;
}

// FUN_800B5A48's scroll in [0, span): the camera in view space through FUN_80081E78, along the yaw, over the divisor,
// plus half the yaw turned since kBallState last changed.
std::int32_t ballScroll(Core &core, std::uint32_t entryRa, std::int32_t span) {
  const std::uint32_t callerSp = core.r[29];
  const std::uint32_t frame = callerSp - kFrameBytes;
  core.r[29] = frame;
  core.mem_w32(frame + kCameraVector, core.mem_r32(kCameraX));
  core.mem_w32(frame + kCameraVector + 4u, core.mem_r32(kCameraY));
  core.mem_w32(frame + kCameraVector + 8u, core.mem_r32(kCameraZ));
  core.r[31] = entryRa;
  psx::cpu::callGuestNow(
      core, "Tekken3 ball backdrop camera", kApplyMatrix, kView, frame + kCameraVector, frame + kViewVector);
  const std::int32_t viewX = s32(core, frame + kViewVector);
  const std::int32_t viewZ = s32(core, frame + kViewVector + 8u);
  core.r[29] = callerSp;
  core.r[31] = entryRa;
  const std::int32_t yaw = s32(core, kCameraYaw);
  const std::int32_t along = mul32(viewX, cosine(core, static_cast<std::uint32_t>(yaw))) +
                             mul32(viewZ, sine(core, static_cast<std::uint32_t>(yaw)));
  const std::int32_t scroll =
      ((along / s32(core, kBallScrollDivisor)) >> kFixed) + ((s32(core, kBallYawAtState) - yaw) >> 1);
  const std::int32_t wrapped = scroll % span;
  return wrapped < 0 ? wrapped + span : wrapped;
}

} // namespace

void StageBackdrop::install(Core &core) const {
  psx::cpu::installNativeOverride(core, kStageDraw, "Tekken3::stageDraw", stageDrawOverride);
}

void StageBackdrop::stageDrawOverride(Core *core) {
  const std::uint32_t entryRa = core->r[31];
  const bool guarded = core->mem_r32(kCallbackRenderGuard) != 0;
  const std::uint32_t gameType = core->mem_r32(kGameType);
  const bool scrolling = !guarded && gameType == kSideScrollGameType;
  const bool dark = !guarded && !scrolling && core->mem_r8(kDarkStage) != 0;
  const bool ball = !guarded && gameType == kBallGameType && !dark && core->mem_r32(kBallState) != kBallHidden;
  psx::cpu::callOriginalToReturn(
      *core, kStageDraw, psx::cpu::ExecutionBudget::currentTurn(*core), "Tekken3::stageDraw original");
  core->r[31] = entryRa;
  if (!scrolling && !ball && !dark) {
    return;
  }
  session(*core).marginPicture.stageDrawn();
  if (dark) {
    return;
  }
  const psx::present::GuestProjectionPlan &plan = session(*core).projectionPlan;
  if (!plan.widescreen()) {
    return;
  }
  const CanvasColumns columns = canvasColumns(plan);
  if (ball) {
    submitBallColumns(*core, columns.left, columns.right);
  } else {
    submitScrollColumns(*core, columns.left, columns.right);
  }
  core->r[31] = entryRa;
}

// FUN_800B4914's column loop over the columns whose 64 pixels meet the canvas outside retail's seven. Retail
// starts at x = 64 * (scroll / 64) - scroll and steps one tile right, lowering the row by the slope after every
// column whose map index becomes a multiple of three; a column left of the first rises by the same rule.
void StageBackdrop::submitScrollColumns(Core &core, int leftColumn, int rightColumn) {
  const std::uint32_t buffer = core.mem_r32(kActiveBufferIndex);
  const std::int32_t mapColumns = s32(core, kMapColumns);
  const std::int32_t rows = s32(core, kMapRows);
  const std::uint32_t primitives = core.mem_r32(kPrimitiveBlock);
  if (core.mem_r32(kEndShown) != 0 || rows <= 0 || primitives == 0) {
    return;
  }
  const std::int32_t divisor = s32(core, kScrollDivisor);
  const std::uint32_t angle = core.mem_r32(kSlopeAngle) & 0xFFFu;
  const std::int16_t slopeSine = sine(core, angle);
  const std::int16_t slopeCosine = cosine(core, angle);
  if (divisor == 0 || mapColumns <= 0 || slopeCosine == 0) {
    lucent::error("wide", "Tekken 3 backdrop divisor {}, map columns {}, cosine {}", divisor, mapColumns, slopeCosine);
    std::abort();
  }
  const std::int32_t span = mapColumns * kTile;
  std::int32_t scroll = (s32(core, kScroll) / divisor) % span;
  if (scroll < 0) {
    scroll += span;
  }
  const std::int32_t firstColumn = scroll / kTile;
  const std::int32_t firstX = firstColumn * kTile - scroll;
  const std::int32_t slope = mul32(0xC0000 / slopeCosine, slopeSine);
  const std::int32_t phase = (scroll / 192) * 192 - scroll;
  const std::int32_t topY = static_cast<std::int32_t>(
      (static_cast<std::uint32_t>(horizonY(core, core.r[31], s32(core, kCameraX), 0, kViewDepth) - rows * kTile)
       << kFixed) +
      static_cast<std::uint32_t>(mul32((0xB8000 - phase * (1 << kFixed)) / slopeCosine, slopeSine)));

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
  const std::uint32_t root = core.mem_r32(descriptor + FiniteFrame::kDescriptorTableRoot);
  const std::uint32_t bucket = core.mem_r32(descriptor + FiniteFrame::kDescriptorOtBase) + core.mem_r32(kBucket) * 4u;
  const std::uint32_t node = psx::gpu::guestAddressOf(core.mem_r32(bucket) & psx::gpu::kOtNextAddressMask);
  core.hostPackets.insertBefore(core, root, node, words);
}

// FUN_800B5A48's loop over the columns whose 32 pixels meet the canvas outside retail's fifteen, and the sky TILE's
// margins. Retail starts at x = 32 * (scroll / 32) - scroll at map column scroll / 32 plus the court's offset, and
// steps one tile right per column and one down per row; a row above -2 or below 480 pixels is skipped.
void StageBackdrop::submitBallColumns(Core &core, int leftColumn, int rightColumn) {
  const std::uint32_t primitives = core.mem_r32(kPrimitiveBlock);
  const std::int32_t mapColumns = s32(core, kBallMapColumns);
  const std::int32_t rows = s32(core, kBallMapRows);
  if (primitives == 0 || rows <= 0) {
    return;
  }
  if (mapColumns <= 0 || s32(core, kBallScrollDivisor) == 0) {
    lucent::error(
        "wide", "Tekken 3 ball backdrop map columns {}, divisor {}", mapColumns, s32(core, kBallScrollDivisor));
    std::abort();
  }
  const std::uint32_t entryRa = core.r[31];
  const std::uint32_t buffer = core.mem_r32(kActiveBufferIndex);
  const std::int32_t scroll = ballScroll(core, entryRa, mapColumns * kBallTile);
  const std::uint32_t select = core.mem_r32(kColumnSelect);
  const std::int32_t offset = select == 2u && core.mem_r32(kBallState) != 0 ? 16 : select > 2u ? 10 : 2;
  const std::int32_t firstMapColumn = scroll / kBallTile + offset;
  const std::int32_t firstX = (scroll / kBallTile) * kBallTile - scroll;

  const std::int32_t yaw = s32(core, kCameraYaw);
  const std::int32_t yawSine = sine(core, static_cast<std::uint32_t>(yaw));
  const std::int32_t yawCosine = cosine(core, static_cast<std::uint32_t>(yaw));
  const std::int32_t topY = horizonY(core,
                                     entryRa,
                                     (s32(core, kCameraX) + mul32(yawSine, -kBallDepthOffset)) >> kFixed,
                                     kBallHeight,
                                     (s32(core, kCameraZ) + mul32(yawCosine, kBallDepthOffset)) >> kFixed) -
                            rows * kBallTile;

  const std::uint32_t sprites = primitives + buffer * kBallSpriteBufferStride;
  requireWords(core, sprites, kSpriteWords, "ball sprite");
  const std::uint32_t spriteCode = core.mem_r32(sprites + 4u);
  const std::uint32_t spriteSize = core.mem_r32(sprites + 16u);
  const std::uint32_t tileWords = core.mem_r32(kBallTileWords);
  const std::uint32_t tileCluts = core.mem_r32(kBallTileCluts);
  const auto spriteAt =
      [&](std::int32_t row, std::int32_t column, std::int32_t x, std::int32_t y, std::vector<std::uint32_t> &words) {
        const MapColumn source = panoramaColumn(firstMapColumn, column, mapColumns);
        const std::uint32_t tile = static_cast<std::uint32_t>(source.column + row * mapColumns) * 2u;
        const std::uint32_t texel = core.mem_r16(tileWords + tile);
        const std::uint32_t clut = core.mem_r16(tileCluts + tile);
        const std::uint32_t texture = (clut << 16u) | (((texel & 0x38u) << 2u) << 8u) | ((texel & 7u) << 5u);
        words.push_back(kDrawModeDither | ((texel >> 8u) & 0x10u) | ((texel >> 8u) & 0xFu));
        if (!source.mirrored) {
          words.insert(words.end(), {spriteCode, screenWord(x, y), texture, spriteSize});
          return;
        }
        // A sprite cannot be turned over, so the tile goes in a texel column at a time.
        for (std::int32_t strip = 0; strip < kBallTile; ++strip) {
          words.insert(words.end(),
                       {spriteCode,
                        screenWord(x + strip, y),
                        texture + static_cast<std::uint32_t>(kBallTile - 1 - strip),
                        (spriteSize & 0xFFFF0000u) | 1u});
        }
      };

  // Retail's first sprite is its first drawn row's column 0; a recomputed scroll that does not land on it is a
  // wrong reading of FUN_800B5A48, not a picture to show.
  for (std::int32_t row = 0; row < rows; ++row) {
    const std::int32_t y = topY + row * kBallTile;
    if (y * (1 << kFixed) < kBallTopLimit || y * (1 << kFixed) > kBottomLimit) {
      continue;
    }
    std::vector<std::uint32_t> expected;
    spriteAt(row, 0, firstX, y, expected);
    if (core.mem_r32(sprites + 8u) != expected[2] || core.mem_r32(sprites + 12u) != expected[3]) {
      lucent::error("wide",
                    "Tekken 3 ball backdrop column 0 is xy {:08X} uv {:08X}, retail drew {:08X} {:08X}",
                    expected[2],
                    expected[3],
                    core.mem_r32(sprites + 8u),
                    core.mem_r32(sprites + 12u));
      std::abort();
    }
    break;
  }

  std::int32_t lowest = 0;
  while (firstX + (lowest - 1) * kBallTile + kBallTile > leftColumn) {
    --lowest;
  }
  std::int32_t highest = kBallRetailColumns - 1;
  while (firstX + (highest + 1) * kBallTile < rightColumn) {
    ++highest;
  }
  // Retail links a sprite, then its draw mode, at the head of the bucket: the walk meets rows last to first, columns
  // right to left, each draw mode before its sprite.
  std::vector<std::uint32_t> words;
  for (std::int32_t row = rows - 1; row >= 0; --row) {
    const std::int32_t y = topY + row * kBallTile;
    if (y * (1 << kFixed) < kBallTopLimit || y * (1 << kFixed) > kBottomLimit) {
      continue;
    }
    for (std::int32_t column = highest; column >= lowest; --column) {
      if (column < 0 || column >= kBallRetailColumns) {
        spriteAt(row, column, firstX + column * kBallTile, y, words);
      }
    }
  }

  const std::uint32_t sky = kBallSky + buffer * kBallSkyStride;
  requireWords(core, sky, kSkyWords, "ball sky");
  const std::uint32_t skyColour = core.mem_r32(sky + 4u);
  const std::uint32_t skyPlace = core.mem_r32(sky + 8u);
  const std::uint32_t skySize = core.mem_r32(sky + 12u);
  const auto skyX = static_cast<std::int16_t>(skyPlace & 0xFFFFu);
  const auto skyY = static_cast<std::int16_t>(skyPlace >> 16u);
  const auto skyWidth = static_cast<std::int16_t>(skySize & 0xFFFFu);
  const std::uint32_t skyHeight = skySize & 0xFFFF0000u;
  std::vector<std::uint32_t> skyWords;
  if (leftColumn < skyX) {
    skyWords.insert(
        skyWords.end(),
        {skyColour, screenWord(leftColumn, skyY), skyHeight | static_cast<std::uint32_t>(skyX - leftColumn)});
  }
  if (skyX + skyWidth < rightColumn) {
    skyWords.insert(skyWords.end(),
                    {skyColour,
                     screenWord(skyX + skyWidth, skyY),
                     skyHeight | static_cast<std::uint32_t>(rightColumn - skyX - skyWidth)});
  }

  const std::uint32_t descriptor = core.mem_r32(FiniteFrame::kCurrentBuffer);
  const std::uint32_t root = core.mem_r32(descriptor + FiniteFrame::kDescriptorTableRoot);
  const std::uint32_t otBase = core.mem_r32(descriptor + FiniteFrame::kDescriptorOtBase);
  const auto head = [&](std::uint32_t bucket) {
    return psx::gpu::guestAddressOf(core.mem_r32(otBase + bucket * 4u) & psx::gpu::kOtNextAddressMask);
  };
  if (!words.empty()) {
    core.hostPackets.insertBefore(core, root, head(kBallSpriteBucket), words);
  }
  if (!skyWords.empty()) {
    core.hostPackets.insertBefore(core, root, head(kBallSkyBucket), skyWords);
  }
  core.r[31] = entryRa;
}

} // namespace tekken3::widescreen
