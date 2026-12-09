#include "widescreen/ground_grid.h"

#include "core.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "runtime/session.h"
#include "widescreen/widescreen.h"

#include <cstdint>

namespace tekken3::widescreen {
namespace {

constexpr std::uint32_t kGroundGrid = 0x80048FF8u;
constexpr std::uint32_t kProjectGrid = 0x8004ADC4u;
constexpr std::uint32_t kTransformGrid = 0x8004A364u;
constexpr std::uint32_t kDistance = 0x80081CD8u;
constexpr std::uint32_t kScratch = 0x1F800000u;

// Grid shape and tile table (0x8009E780 tile size, 0x8009E82C vertex count, 0x8009E824/0x8009E828 columns/rows).
constexpr std::uint32_t kTileSize = 0x8009E780u;
constexpr std::uint32_t kVertexCount = 0x8009E82Cu;
constexpr std::uint32_t kColumns = 0x8009E824u;
constexpr std::uint32_t kRows = 0x8009E828u;
constexpr std::uint32_t kViewCopy = 0x8009E800u;
constexpr std::uint32_t kTileTable = 0x8009E7F8u;
constexpr std::uint32_t kTileOrder = 0x8009E790u;
constexpr std::uint32_t kFadeTable = 0x8001DF6Cu;
constexpr std::uint32_t kOrderingTables = 0x800A8C54u;
constexpr std::uint32_t kStage = 0x800ADD14u;
constexpr std::uint32_t kBuffer = 0x800ADEFCu;
constexpr std::uint32_t kGameType = 0x800AFA88u;
constexpr std::uint32_t kCameraX = 0x800A85D4u;
constexpr std::uint32_t kCameraZ = 0x800A85DCu;
constexpr std::uint32_t kFocusLeft = 0x800AA190u;
constexpr std::uint32_t kFocusRight = 0x800ABA1Cu;
constexpr std::uint32_t kFocusLeftZ = 0x800AA198u;
constexpr std::uint32_t kFocusRightZ = 0x800ABA24u;
constexpr std::uint32_t kFadeScale = 0x800AE21Cu;

constexpr std::uint16_t kRowLimit = 0x1E0;

std::int32_t s32(Core &core, std::uint32_t address) {
  return static_cast<std::int32_t>(core.mem_r32(address));
}

// Guest 32-bit multiply (low word).
std::int32_t mul32(std::int32_t a, std::int32_t b) {
  return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) * static_cast<std::uint32_t>(b));
}

} // namespace

void GroundGrid::install(Core &core) const {
  psx::cpu::installNativeOverride(core, kGroundGrid, "Tekken3::groundGrid", groundGridOverride);
}

void GroundGrid::originalGroundGrid(Core *core) {
  psx::cpu::callOriginalToReturn(
      *core, kGroundGrid, psx::cpu::ExecutionBudget::currentTurn(*core), "Tekken3::groundGrid original");
}

void GroundGrid::groundGridOverride(Core *core) {
  const psx::present::GuestProjectionPlan &plan = session(*core).projectionPlan;
  if (!plan.widescreen()) {
    originalGroundGrid(core);
    return;
  }
  const CanvasColumns columns = canvasColumns(plan);
  submit(*core, columns.left, columns.right);
}

// A readable port of FUN_80048FF8: retail rejects a quad unless one of its vertices has 0 <= x < 368 (an unsigned
// halfword compare), so quads wholly inside a margin never reach the ordering table. Here the x test is the
// canvas range [leftColumn, rightColumn).
void GroundGrid::submit(Core &core, int leftColumn, int rightColumn) {
  const std::uint32_t entryRa = core.r[31];
  const std::uint32_t viewPosition = core.r[4];
  const std::int32_t tile = s32(core, kTileSize);
  const std::int32_t columnCount = s32(core, kColumns);
  const std::int32_t rowCount = s32(core, kRows);
  const std::int32_t vertexCount = s32(core, kVertexCount);

  std::int32_t along = s32(core, viewPosition) + tile / 2;
  std::int32_t across = s32(core, viewPosition + 8u) + tile / 2;
  std::int32_t column = along / tile;
  const std::uint32_t vertexBytes = static_cast<std::uint32_t>((vertexCount + 2) * 4);
  const std::uint32_t viewCopy = kScratch + vertexBytes;
  const std::uint32_t shade = kScratch + 0x20u + vertexBytes;
  const std::uint32_t depth = shade + static_cast<std::uint32_t>(((vertexCount + 3) / 2) * 2);
  if (along < 0) {
    --column;
  }
  const std::int32_t originAlong = mul32(column, tile);
  std::int32_t row = across / tile;
  if (across < 0) {
    --row;
  }
  column %= columnCount;
  const std::int32_t originAcross = mul32(row, tile);
  if (column < 0) {
    column += columnCount;
  }
  row %= rowCount;
  if (row < 0) {
    row += rowCount;
  }
  std::int32_t tileRow = rowCount - (row + 1);

  for (std::uint32_t word = 0; word < 8; ++word) {
    core.mem_w32(viewCopy + word * 4u, core.mem_r32(kViewCopy + word * 4u));
  }
  core.r[31] = entryRa;
  psx::cpu::callGuestNow(core, "Tekken3 ground grid projection", kProjectGrid, originAlong, 0u, originAcross);
  const std::uint32_t stage = core.mem_r32(kStage);
  core.r[31] = entryRa;
  psx::cpu::callGuestNow(
      core, "Tekken3 ground grid transform", kTransformGrid, core.mem_r32(stage + 0xCu), kScratch, depth,
      core.mem_r32(stage + 0x10u));
  for (std::uint32_t index = 0; index < static_cast<std::uint32_t>(vertexCount + 3) >> 2; ++index) {
    core.mem_w32(shade + index * 4u, 0xFFFFFFFFu);
  }

  const std::uint32_t orderingBase = core.mem_r32(core.mem_r32(kOrderingTables) + 4u) /* iVar2 */;
  const std::uint32_t cellTable = core.mem_r32(stage + 0x1Cu);
  std::uint32_t packet = stage == 0 ? 0u : stage + core.mem_r32(kBuffer) * 0x1450u + 0x5E4u;

  std::int32_t focusDistance;
  if (core.mem_r32(kGameType) == 8u) {
    focusDistance = s32(core, kCameraZ);
    if (focusDistance < 0) {
      focusDistance = -focusDistance;
    }
  } else {
    const std::int32_t dx = s32(core, kCameraX) - (s32(core, kFocusLeft) + s32(core, kFocusRight)) / 2;
    const std::int32_t dz = s32(core, kCameraZ) - (s32(core, kFocusLeftZ) + s32(core, kFocusRightZ)) / 2;
    core.r[31] = entryRa;
    psx::cpu::callGuestNow(core, "Tekken3 ground grid distance", kDistance, mul32(dx, dx) + mul32(dz, dz));
    focusDistance = static_cast<std::int32_t>(core.r[2]);
  }

  const std::int32_t startColumn = column;
  for (std::int32_t gridRow = 0; gridRow < rowCount; ++gridRow) {
    std::int32_t tileColumn = startColumn;
    std::uint32_t slot = packet + 0xCu * 4u;
    for (std::int32_t gridColumn = 0; gridColumn < columnCount; ++gridColumn) {
      const std::int32_t cellOffset = static_cast<std::int16_t>(gridColumn * 4 + gridRow * 0x28);
      std::uint32_t corners = core.mem_r32(cellTable + static_cast<std::uint32_t>(cellOffset));
      const std::uint32_t c0 = corners & 0xFFu;
      const std::uint32_t c1 = corners >> 8 & 0xFFu;
      const std::uint32_t c2 = corners >> 16 & 0xFFu;
      const std::uint32_t c3 = corners >> 24;
      const auto vertexX = [&](std::uint32_t index) {
        return static_cast<std::int16_t>(core.mem_r16(kScratch + index * 4u));
      };
      const auto vertexY = [&](std::uint32_t index) {
        return static_cast<std::int16_t>(core.mem_r16(kScratch + 2u + index * 4u));
      };
      const auto rowVisible = [&](std::uint32_t index) { return vertexY(index) > -1 && vertexY(index) < kRowLimit; };
      const auto columnVisible = [&](std::uint32_t index) {
        return vertexX(index) >= leftColumn && vertexX(index) < rightColumn;
      };
      const auto hasDepth = [&](std::uint32_t index) { return core.mem_r16(depth + index * 2u) != 0; };
      if (hasDepth(c0) && hasDepth(c1) && hasDepth(c2) && hasDepth(c3) &&
          (rowVisible(c0) || rowVisible(c1) || rowVisible(c2) || rowVisible(c3)) &&
          (columnVisible(c0) || columnVisible(c1) || columnVisible(c2) || columnVisible(c3))) {
        copyProjectedVertex(core, kScratch + c0 * 4u, slot - 10u * 4u);
        copyProjectedVertex(core, kScratch + c1 * 4u, slot - 7u * 4u);
        copyProjectedVertex(core, kScratch + c2 * 4u, slot - 4u * 4u);
        const std::uint32_t tiles = core.mem_r32(kTileTable);
        copyProjectedVertex(core, kScratch + c3 * 4u, slot - 1u * 4u);
        std::uint32_t texel = tiles + static_cast<std::uint32_t>(tileRow * 0x50 + 4 + tileColumn * 8);
        std::uint32_t attributes = core.mem_r32(texel);
        const std::uint8_t order = core.mem_r8(kTileOrder + static_cast<std::uint32_t>(tileColumn + tileRow * 10));
        const std::uint32_t uvWord = core.mem_r32(texel + 4u);
        const std::uint32_t offsets = viewCopy + (attributes >> 0x1E) * 8u;
        if (static_cast<std::int16_t>(core.mem_r16(tiles + 0x326u)) != 0) {
          std::uint32_t colour = packet + 4u;
          std::uint32_t colourAlias = packet + 5u;
          for (int corner = 4; corner > 0; --corner) {
            const std::uint32_t vertex = corners & 0xFFu;
            std::uint8_t shadeValue = core.mem_r8(shade + vertex);
            if (shadeValue == 0xFFu) {
              std::int32_t distance =
                  static_cast<std::int32_t>(core.mem_r16(depth + vertex * 2u)) - focusDistance;
              if (distance < 0) {
                distance = 0;
              }
              const std::int32_t scaled = mul32(distance, 0x4000000 / s32(core, kFadeScale)) >> 16;
              const std::int32_t entry = scaled < 0x400 ? scaled : 0x3FF;
              std::int32_t level =
                  (mul32(core.mem_r8(kFadeTable + static_cast<std::uint32_t>(entry)),
                         static_cast<std::int16_t>(core.mem_r16(tiles + 0x326u))) >> 7) + 0x80;
              if (level < 0) {
                level = 0;
              } else if (level > 0xFE) {
                level = 0xFE;
              }
              shadeValue = static_cast<std::uint8_t>(level);
              core.mem_w8(shade + vertex, shadeValue);
            }
            core.mem_w8(colourAlias + 1u, shadeValue);
            core.mem_w8(colourAlias, shadeValue);
            colourAlias += 0xCu;
            core.mem_w8(colour, shadeValue);
            colour += 12u;
            corners >>= 8;
          }
        }
        std::uint32_t base = attributes & 0xFFFFu;
        const std::uint32_t orientation = (attributes & 0x3FFFFFFFu) >> 0x10 & 0x600u;
        attributes &= 0x39FF0000u;
        const auto offset = [&](std::uint32_t index) { return static_cast<std::uint32_t>(core.mem_r16(offsets + index * 2u)); };
        if (orientation == 0) {
          core.mem_w32(slot - 9u * 4u, uvWord | (base + offset(0)));
          core.mem_w32(slot - 6u * 4u, attributes | (base + offset(1)));
          core.mem_w32(slot - 3u * 4u, base + offset(2));
          base += offset(3);
        } else if (orientation == 0x200) {
          core.mem_w32(slot - 9u * 4u, uvWord | (base + offset(1)));
          core.mem_w32(slot - 6u * 4u, attributes | (base + offset(0)));
          core.mem_w32(slot - 3u * 4u, base + offset(3));
          base += offset(2);
        } else if (orientation == 0x400) {
          core.mem_w32(slot - 9u * 4u, uvWord | (base + offset(2)));
          core.mem_w32(slot - 6u * 4u, attributes | (base + offset(3)));
          core.mem_w32(slot - 3u * 4u, base + offset(0));
          base += offset(1);
        } else {
          core.mem_w32(slot - 9u * 4u, uvWord | (base + offset(3)));
          core.mem_w32(slot - 6u * 4u, attributes | (base + offset(2)));
          core.mem_w32(slot - 3u * 4u, base + offset(1));
          base += offset(0);
        }
        core.mem_w32(slot, base);
        const std::uint32_t link = orderingBase + 0xFF4u - static_cast<std::uint32_t>(order) * 4u;
        core.mem_w32(packet, core.mem_r32(link) & 0xFFFFFFu | 0xC000000u);
        core.mem_w32(link, core.mem_r32(link) & 0xFF000000u | (packet & 0xFFFFFFu));
      }
      slot += 0xDu * 4u;
      ++tileColumn;
      packet += 0xDu * 4u;
      if (columnCount <= tileColumn) {
        tileColumn = 0;
      }
    }
    --tileRow;
    if (tileRow < 0) {
      tileRow = rowCount - 1;
    }
  }
}

} // namespace tekken3::widescreen
