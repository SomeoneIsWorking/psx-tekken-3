// The overlay backdrops StageDraw (FUN_8006D7CC) draws instead of the stage: the side-scrolling mode's columns of
// 64x64 sprites (game type 8, FUN_800B4914) and Tekken Ball's beach of 32x32 sprites under a sky tile (game type 7,
// FUN_800B5A48); the canvas margins show the columns retail never reaches.
#pragma once

#include <cstdint>

class Core;

namespace tekken3::widescreen {

// StageDraw runs its retail body; on a backdrop branch the buffer then holds world in its margins, and at 16:9 the
// backdrop columns retail never reaches are drawn into the same buckets as host packets.
class StageBackdrop final {
public:
  void install(Core &core) const;

private:
  static void stageDrawOverride(Core *core);
  static void submitScrollColumns(Core &core, int leftColumn, int rightColumn);
  static void submitBallColumns(Core &core, int leftColumn, int rightColumn);
};

} // namespace tekken3::widescreen
