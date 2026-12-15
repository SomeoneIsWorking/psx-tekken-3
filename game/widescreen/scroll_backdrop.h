// The side-scrolling mode's tiled backdrop (game type 8, overlay FUN_800B4914): the columns of 64x64 sprites the
// canvas margins show beyond retail's seven.
#pragma once

class Core;

namespace tekken3::widescreen {

// StageDraw (FUN_8006D7CC) runs its retail body; on the side-scrolling branch the buffer then holds world in its
// margins, and at 16:9 the backdrop columns retail never reaches are drawn into the same bucket as host packets.
class ScrollBackdrop final {
public:
  void install(Core &core) const;

private:
  static void stageDrawOverride(Core *core);
  static void submitMarginColumns(Core &core, int leftColumn, int rightColumn);
};

} // namespace tekken3::widescreen
