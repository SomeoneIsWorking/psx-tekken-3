#include "widescreen/margin_picture.h"

#include "core.h"
#include "gp0_command.h"
#include "ordering_table.h"

namespace tekken3::widescreen {
namespace {

using frame::FiniteFrame;

// The descriptor's DrawOTag root, as the frame callback (FUN_800817C8) passes it.
constexpr std::uint32_t kDescriptorTableRoot = 0x10u;

// Whether any packet of the table draws a polygon, line or rectangle. A body that draws nothing still links the
// per-frame VRAM copy and a no-op (0x80098C64, 0x80098C78).
bool tableDraws(Core &core, std::uint32_t descriptor) {
  psx::gpu::OrderingTableCursor cursor(core, core.mem_r32(descriptor + kDescriptorTableRoot));
  do {
    const psx::gpu::OtNode &node = cursor.node();
    for (unsigned word = 0; word < node.gp0WordCount();) {
      const std::uint32_t command = core.mem_r32(psx::gpu::guestAddressOf(node.gp0WordRamOffset(word)));
      if (psx::gpu::Gp0Command(command).isDrawable()) {
        return true;
      }
      word += static_cast<unsigned>(psx::gpu::Gp0Command::packetWordCount(command));
    }
  } while (cursor.advance());
  return false;
}

} // namespace

void MarginPicture::bodyComplete(Core &core) {
  const std::uint32_t descriptor = core.mem_r32(FiniteFrame::kCurrentBuffer);
  const std::optional<std::uint32_t> index = FiniteFrame::bufferIndex(descriptor);
  if (index && (drawing_ || tableDraws(core, descriptor))) {
    world_[*index] = drawing_;
  }
  drawing_ = false;
}

psx::present::PictureBeyondBuffer MarginPicture::submitted(Core &core) const {
  const std::optional<std::uint32_t> index = FiniteFrame::bufferIndex(core.mem_r32(FiniteFrame::kPriorBuffer));
  if (index && world_[*index]) {
    return {};
  }
  return {.picture = {0, 0}};
}

} // namespace tekken3::widescreen
