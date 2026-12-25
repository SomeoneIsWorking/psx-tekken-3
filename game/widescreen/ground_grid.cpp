#include "widescreen/ground_grid.h"

#include "core.h"
#include "frame/finite_frame.h"
#include "gp0_primitive_decode.h"
#include "guest_call.h"
#include "guest_redraw.h"
#include "native_dispatch.h"
#include "runtime/session.h"
#include "widescreen/guest_arith.h"
#include "widescreen/widescreen.h"

#include <lucent/log.h>

#include <cstdint>
#include <cstdlib>
#include <optional>
#include <vector>

namespace tekken3::widescreen {
namespace {

using frame::FiniteFrame;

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
constexpr std::uint32_t kStage = 0x800ADD14u;
constexpr std::uint32_t kBuffer = 0x800ADEFCu;
constexpr std::uint32_t kGameType = 0x800AFA88u;
constexpr std::uint32_t kCameraX = 0x800A85D4u;
constexpr std::uint32_t kCameraZ = 0x800A85DCu;
constexpr std::uint32_t kCameraYaw = 0x800A85C4u;
constexpr std::uint32_t kFocusLeft = 0x800AA190u;
constexpr std::uint32_t kFocusRight = 0x800ABA1Cu;
constexpr std::uint32_t kFocusLeftZ = 0x800AA198u;
constexpr std::uint32_t kFocusRightZ = 0x800ABA24u;
constexpr std::uint32_t kFadeScale = 0x800AE21Cu;

constexpr std::uint16_t kRowLimit = 0x1E0;
// A cell's POLY_GT4 packet: its tag, then twelve words; RetailCell writes them at these indices.
constexpr std::uint32_t kPacketWords = 13u;
constexpr std::uint32_t kGt4Words = 12u;
constexpr std::uint32_t kVertexWord[4] = {2u, 5u, 8u, 11u};
constexpr std::uint32_t kColourWord[4] = {1u, 4u, 7u, 10u};
constexpr std::uint32_t kTexelWord[4] = {3u, 6u, 9u, 12u};

// Where FUN_80048FF8 put this frame's grid: the tile cell it starts at, its scratch buffers and its packets.
struct Grid {
  std::int32_t tile = 0;
  std::int32_t columnCount = 0;
  std::int32_t rowCount = 0;
  std::int32_t vertexCount = 0;
  std::int32_t originAlong = 0;
  std::int32_t originAcross = 0;
  std::int32_t startColumn = 0;
  std::int32_t startTileRow = 0;
  std::uint32_t viewCopy = 0;
  std::uint32_t shade = 0;
  std::uint32_t depth = 0;
  std::uint32_t orderingBase = 0;
  std::uint32_t cellTable = 0;
  std::uint32_t packets = 0;
  std::int32_t focusDistance = 0;
};

Grid gridAround(Core &core, std::uint32_t viewPosition) {
  Grid grid;
  grid.tile = s32(core, kTileSize);
  grid.columnCount = s32(core, kColumns);
  grid.rowCount = s32(core, kRows);
  grid.vertexCount = s32(core, kVertexCount);
  const std::int32_t along = s32(core, viewPosition) + grid.tile / 2;
  const std::int32_t across = s32(core, viewPosition + 8u) + grid.tile / 2;
  std::int32_t column = along / grid.tile;
  const std::uint32_t vertexBytes = static_cast<std::uint32_t>((grid.vertexCount + 2) * 4);
  grid.viewCopy = kScratch + vertexBytes;
  grid.shade = kScratch + 0x20u + vertexBytes;
  grid.depth = grid.shade + static_cast<std::uint32_t>(((grid.vertexCount + 3) / 2) * 2);
  if (along < 0) {
    --column;
  }
  grid.originAlong = mul32(column, grid.tile);
  std::int32_t row = across / grid.tile;
  if (across < 0) {
    --row;
  }
  column %= grid.columnCount;
  grid.originAcross = mul32(row, grid.tile);
  if (column < 0) {
    column += grid.columnCount;
  }
  row %= grid.rowCount;
  if (row < 0) {
    row += grid.rowCount;
  }
  grid.startColumn = column;
  grid.startTileRow = grid.rowCount - (row + 1);
  return grid;
}

// The grid's vertices projected around (along, across) into the scratchpad, their shades not yet taken. `call` runs a
// guest routine with three or four arguments.
template <typename Call>
void project(Core &core, const Grid &grid, std::int32_t along, std::int32_t across, Call call) {
  for (std::uint32_t word = 0; word < 8; ++word) {
    core.mem_w32(grid.viewCopy + word * 4u, core.mem_r32(kViewCopy + word * 4u));
  }
  call(kProjectGrid, static_cast<std::uint32_t>(along), 0u, static_cast<std::uint32_t>(across), 0u);
  const std::uint32_t stage = core.mem_r32(kStage);
  call(kTransformGrid, core.mem_r32(stage + 0xCu), kScratch, grid.depth, core.mem_r32(stage + 0x10u));
  for (std::uint32_t index = 0; index < static_cast<std::uint32_t>(grid.vertexCount + 3) >> 2; ++index) {
    core.mem_w32(grid.shade + index * 4u, 0xFFFFFFFFu);
  }
}

// A cell's packet in guest RAM, as FUN_80048FF8 writes it: vertices with their places, colour and texel words.
class RetailCell {
public:
  RetailCell(Core &core, std::uint32_t packet) : core_(core), packet_(packet) {}
  void vertex(std::uint32_t word, std::uint32_t source) {
    copyProjectedVertex(core_, source, packet_ + word * 4u);
  }
  void store(std::uint32_t word, std::uint32_t value) {
    core_.mem_w32(packet_ + word * 4u, value);
  }
  [[nodiscard]] std::uint32_t load(std::uint32_t word) const {
    return core_.mem_r32(packet_ + word * 4u);
  }

private:
  Core &core_;
  std::uint32_t packet_;
};

// The same packet held by the host: its twelve words after the tag, each vertex keeping its place.
class HostCell {
public:
  HostCell(Core &core, std::uint32_t packet) : core_(core) {
    for (std::uint32_t word = 1; word <= kGt4Words; ++word) {
      words_.store(word - 1u, core.mem_r32(packet + word * 4u));
    }
  }
  void vertex(std::uint32_t word, std::uint32_t source) {
    const std::uint32_t value = core_.mem_r32(source);
    const std::optional<psx::cpu::NotedPlace> place = core_.vertexPlaces.at(source, value);
    if (!place) {
      words_.store(word - 1u, value);
      return;
    }
    words_.storeVertex(word - 1u, psx::gte::ProjectedVertex(value, place->place));
    site_ = place->site;
  }
  void store(std::uint32_t word, std::uint32_t value) {
    words_.store(word - 1u, value);
  }
  [[nodiscard]] std::uint32_t load(std::uint32_t word) const {
    return words_.word(word - 1u);
  }
  [[nodiscard]] const psx::gpu::PacketBuffer<kGt4Words> &words() const {
    return words_;
  }
  [[nodiscard]] std::uint32_t site() const {
    return site_;
  }

private:
  Core &core_;
  psx::gpu::PacketBuffer<kGt4Words> words_;
  std::uint32_t site_ = 0;
};

// FUN_80048FF8's body for one cell of the projected grid: false when it rejects the cell, else its packet written
// into `cell` and its ordering-table depth into `order`. Retail's x test is the canvas columns [left, right).
template <typename Cell>
bool emitCell(Core &core,
              const Grid &grid,
              std::int32_t gridRow,
              std::int32_t gridColumn,
              std::int32_t tileRow,
              std::int32_t tileColumn,
              int leftColumn,
              int rightColumn,
              Cell &cell,
              std::uint8_t &order) {
  const std::int32_t cellOffset = static_cast<std::int16_t>(gridColumn * 4 + gridRow * 0x28);
  std::uint32_t corners = core.mem_r32(grid.cellTable + static_cast<std::uint32_t>(cellOffset));
  const std::uint32_t corner[4] = {corners & 0xFFu, corners >> 8 & 0xFFu, corners >> 16 & 0xFFu, corners >> 24};
  const auto vertexX = [&](std::uint32_t index) {
    return static_cast<std::int16_t>(core.mem_r16(kScratch + index * 4u));
  };
  const auto vertexY = [&](std::uint32_t index) {
    return static_cast<std::int16_t>(core.mem_r16(kScratch + 2u + index * 4u));
  };
  const auto rowVisible = [&](std::uint32_t index) {
    return vertexY(index) > -1 && vertexY(index) < kRowLimit;
  };
  const auto columnVisible = [&](std::uint32_t index) {
    return vertexX(index) >= leftColumn && vertexX(index) < rightColumn;
  };
  const auto hasDepth = [&](std::uint32_t index) {
    return core.mem_r16(grid.depth + index * 2u) != 0;
  };
  if (!(hasDepth(corner[0]) && hasDepth(corner[1]) && hasDepth(corner[2]) && hasDepth(corner[3]) &&
        (rowVisible(corner[0]) || rowVisible(corner[1]) || rowVisible(corner[2]) || rowVisible(corner[3])) &&
        (columnVisible(corner[0]) || columnVisible(corner[1]) || columnVisible(corner[2]) ||
         columnVisible(corner[3])))) {
    return false;
  }
  for (std::uint32_t k = 0; k < 4; ++k) {
    cell.vertex(kVertexWord[k], kScratch + corner[k] * 4u);
  }
  const std::uint32_t tiles = core.mem_r32(kTileTable);
  const std::uint32_t texel = tiles + static_cast<std::uint32_t>(tileRow * 0x50 + 4 + tileColumn * 8);
  std::uint32_t attributes = core.mem_r32(texel);
  order = core.mem_r8(kTileOrder + static_cast<std::uint32_t>(tileColumn + tileRow * 10));
  const std::uint32_t uvWord = core.mem_r32(texel + 4u);
  const std::uint32_t offsets = grid.viewCopy + (attributes >> 0x1E) * 8u;
  const auto fade = static_cast<std::int16_t>(core.mem_r16(tiles + 0x326u));
  if (fade != 0) {
    for (std::uint32_t k = 0; k < 4; ++k) {
      const std::uint32_t vertex = corners & 0xFFu;
      std::uint8_t shadeValue = core.mem_r8(grid.shade + vertex);
      if (shadeValue == 0xFFu) {
        std::int32_t distance = static_cast<std::int32_t>(core.mem_r16(grid.depth + vertex * 2u)) - grid.focusDistance;
        if (distance < 0) {
          distance = 0;
        }
        const std::int32_t scaled = mul32(distance, 0x4000000 / s32(core, kFadeScale)) >> 16;
        const std::int32_t entry = scaled < 0x400 ? scaled : 0x3FF;
        std::int32_t level = (mul32(core.mem_r8(kFadeTable + static_cast<std::uint32_t>(entry)), fade) >> 7) + 0x80;
        if (level < 0) {
          level = 0;
        } else if (level > 0xFE) {
          level = 0xFE;
        }
        shadeValue = static_cast<std::uint8_t>(level);
        core.mem_w8(grid.shade + vertex, shadeValue);
      }
      // The guest stores the shade into the colour's three channel bytes; its command byte stays.
      const std::uint32_t grey = shadeValue * 0x010101u;
      cell.store(kColourWord[k], (cell.load(kColourWord[k]) & 0xFF000000u) | grey);
      corners >>= 8;
    }
  }
  std::uint32_t base = attributes & 0xFFFFu;
  const std::uint32_t orientation = (attributes & 0x3FFFFFFFu) >> 0x10 & 0x600u;
  attributes &= 0x39FF0000u;
  const auto offset = [&](std::uint32_t index) {
    return static_cast<std::uint32_t>(core.mem_r16(offsets + index * 2u));
  };
  // Each orientation's texel corner for the cell's corners 0..3.
  const std::uint32_t turn = orientation == 0 ? 0u : orientation == 0x200 ? 1u : orientation == 0x400 ? 2u : 3u;
  constexpr std::uint32_t kTexelCorner[4][4] = {{0, 1, 2, 3}, {1, 0, 3, 2}, {2, 3, 0, 1}, {3, 2, 1, 0}};
  const std::uint32_t *texelCorner = kTexelCorner[turn];
  cell.store(kTexelWord[0], uvWord | (base + offset(texelCorner[0])));
  cell.store(kTexelWord[1], attributes | (base + offset(texelCorner[1])));
  cell.store(kTexelWord[2], base + offset(texelCorner[2]));
  cell.store(kTexelWord[3], base + offset(texelCorner[3]));
  return true;
}

std::uint32_t orderingLink(const Grid &grid, std::uint8_t order) {
  return grid.orderingBase + 0xFF4u - static_cast<std::uint32_t>(order) * 4u;
}

// `visit(gridRow, gridColumn, tileRow, tileColumn, packet)` for every cell, in retail's order.
template <typename Visit> void forEachCell(const Grid &grid, Visit visit) {
  std::int32_t tileRow = grid.startTileRow;
  std::uint32_t packet = grid.packets;
  for (std::int32_t gridRow = 0; gridRow < grid.rowCount; ++gridRow) {
    std::int32_t tileColumn = grid.startColumn;
    for (std::int32_t gridColumn = 0; gridColumn < grid.columnCount; ++gridColumn) {
      visit(gridRow, gridColumn, tileRow, tileColumn, packet);
      ++tileColumn;
      packet += kPacketWords * 4u;
      if (grid.columnCount <= tileColumn) {
        tileColumn = 0;
      }
    }
    --tileRow;
    if (tileRow < 0) {
      tileRow = grid.rowCount - 1;
    }
  }
}

// The grid is a square of tiles around the fighters that retail's 4:3 view never sees the sides of; the canvas does.
// The tiles repeat every grid width, so the same grid one width to each side across the camera's view (along its
// x when the camera looks along z, else along z) is the floor there. Only cells reaching a margin column are drawn,
// each before its tile depth's ordering-table entry.
void submitSides(Core &core, const Grid &grid, int leftColumn, int rightColumn) {
  const auto yaw = static_cast<std::uint32_t>(s32(core, kCameraYaw));
  const bool sidesAlong = std::abs(cosine(core, yaw)) >= std::abs(sine(core, yaw));
  struct SideCell {
    HostCell cell;
    std::uint8_t order;
  };
  std::vector<SideCell> cells;
  {
    psx::present::GuestRedraw redraw(core);
    for (const std::int32_t side : {-1, 1}) {
      const std::int32_t along = grid.originAlong + (sidesAlong ? side * grid.columnCount * grid.tile : 0);
      const std::int32_t across = grid.originAcross + (sidesAlong ? 0 : side * grid.rowCount * grid.tile);
      bool ran = true;
      project(core,
              grid,
              along,
              across,
              [&](std::uint32_t entry, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3) {
                const std::uint32_t arguments[4] = {a0, a1, a2, a3};
                ran = ran && redraw.run(entry, arguments);
              });
      if (!ran) {
        lucent::error("wide", "Tekken 3 ground grid side {} did not project", side);
        std::abort();
      }
      forEachCell(
          grid,
          [&](std::int32_t gridRow,
              std::int32_t gridColumn,
              std::int32_t tileRow,
              std::int32_t tileColumn,
              std::uint32_t packet) {
            HostCell cell(core, packet);
            std::uint8_t order = 0;
            if (!emitCell(core, grid, gridRow, gridColumn, tileRow, tileColumn, leftColumn, rightColumn, cell, order)) {
              return;
            }
            // The canvas centres retail's columns [0, width) between its margins.
            const int width = leftColumn + rightColumn;
            bool inMargin = false;
            for (const std::uint32_t word : kVertexWord) {
              const auto x = static_cast<std::int16_t>(cell.load(word) & 0xFFFFu);
              inMargin = inMargin || x < 0 || x >= width;
            }
            if (inMargin) {
              cells.push_back({cell, order});
            }
          });
    }
  }
  const std::uint32_t root =
      core.mem_r32(core.mem_r32(FiniteFrame::kCurrentBuffer) + FiniteFrame::kDescriptorTableRoot);
  for (const SideCell &side : cells) {
    core.hostPackets.insertBefore(
        core, root, orderingLink(grid, side.order), side.cell.words().view(), side.cell.site());
  }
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
// canvas range [leftColumn, rightColumn), and the grid's copies beside it fill the margins past its sides.
void GroundGrid::submit(Core &core, int leftColumn, int rightColumn) {
  const std::uint32_t entryRa = core.r[31];
  Grid grid = gridAround(core, core.r[4]);
  project(core,
          grid,
          grid.originAlong,
          grid.originAcross,
          [&](std::uint32_t entry, std::uint32_t a0, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3) {
            core.r[31] = entryRa;
            if (entry == kProjectGrid) {
              psx::cpu::callGuestNow(core, "Tekken3 ground grid projection", entry, a0, a1, a2);
            } else {
              psx::cpu::callGuestNow(core, "Tekken3 ground grid transform", entry, a0, a1, a2, a3);
            }
          });

  grid.orderingBase = core.mem_r32(core.mem_r32(FiniteFrame::kCurrentBuffer) + FiniteFrame::kDescriptorOtBase);
  const std::uint32_t stage = core.mem_r32(kStage);
  grid.cellTable = core.mem_r32(stage + 0x1Cu);
  grid.packets = stage == 0 ? 0u : stage + core.mem_r32(kBuffer) * 0x1450u + 0x5E4u;
  if (core.mem_r32(kGameType) == 8u) {
    grid.focusDistance = s32(core, kCameraZ);
    if (grid.focusDistance < 0) {
      grid.focusDistance = -grid.focusDistance;
    }
  } else {
    const std::int32_t dx = s32(core, kCameraX) - (s32(core, kFocusLeft) + s32(core, kFocusRight)) / 2;
    const std::int32_t dz = s32(core, kCameraZ) - (s32(core, kFocusLeftZ) + s32(core, kFocusRightZ)) / 2;
    core.r[31] = entryRa;
    psx::cpu::callGuestNow(core, "Tekken3 ground grid distance", kDistance, mul32(dx, dx) + mul32(dz, dz));
    grid.focusDistance = static_cast<std::int32_t>(core.r[2]);
  }

  forEachCell(
      grid,
      [&](std::int32_t gridRow,
          std::int32_t gridColumn,
          std::int32_t tileRow,
          std::int32_t tileColumn,
          std::uint32_t packet) {
        RetailCell cell(core, packet);
        std::uint8_t order = 0;
        if (emitCell(core, grid, gridRow, gridColumn, tileRow, tileColumn, leftColumn, rightColumn, cell, order)) {
          const std::uint32_t link = orderingLink(grid, order);
          core.mem_w32(packet, core.mem_r32(link) & 0xFFFFFFu | 0xC000000u);
          core.mem_w32(link, core.mem_r32(link) & 0xFF000000u | (packet & 0xFFFFFFu));
        }
      });
  submitSides(core, grid, leftColumn, rightColumn);
  core.r[31] = entryRa;
}

} // namespace tekken3::widescreen
