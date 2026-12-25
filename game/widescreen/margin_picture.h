// Whether a frame holds picture beside the display buffer: only the stage draws into the margins.
#pragma once

#include "frame/finite_frame.h"
#include "horizontal_margins.h"

#include <array>

class Core;

namespace tekken3::widescreen {

// A buffer whose last mode body drew the stage (the clipper FUN_8006CC28, or a StageDraw branch without it) holds the
// widened world in its margins; every other body draws a 4:3 2D layout (cards, title, menus, character select, the VS
// screen) and pillarboxes. The answer belongs to the buffer, not the field: the frame callback draws g_PriorBuffer's
// table, which a round end (mode 8 phase 5) draws again while the next body fills the other buffer.
class MarginPicture {
public:
  void stageDrawn() {
    drawing_ = true;
  }

  // The mode body has returned; its buffer is g_CurrentBuffer. A body whose table carries no packet leaves the
  // buffer's picture, and so its answer, as they were (mode 8 phase 6 at a round end).
  void bodyComplete(Core &core);

  // The frame drawing g_PriorBuffer's table, which the frame callback submits.
  [[nodiscard]] psx::present::PictureBeyondBuffer submitted(Core &core) const;

private:
  bool drawing_ = false;
  std::array<bool, frame::FiniteFrame::kBufferCount> world_{};
};

} // namespace tekken3::widescreen
