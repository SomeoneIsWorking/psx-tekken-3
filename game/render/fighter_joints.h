// The vertices two limbs of a fighter share: FUN_80036CAC draws one body part, and averages a joint's projections by
// both parts' matrices on the CPU, in whole pixels. Each averaged vertex gets the place its projections really average.
#pragma once

class Core;

namespace tekken3::render {

class FighterJoints final {
public:
  static void installOverrides(Core &core);

private:
  static void drawPartOverride(Core *core);
};

} // namespace tekken3::render
